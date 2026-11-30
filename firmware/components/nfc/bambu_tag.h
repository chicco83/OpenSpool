// bambu_tag.h — v1.01 — 2026-11-30
// (v1.00 2026-11-28 in components/pn532, namespace esphome::pn532::bambu; spostato in components/nfc
//  con namespace esphome::nfc::bambu il 2026-11-30 per condividerlo tra PN532 e RC522)
// Lettura dei tag RFID originali Bambu Lab (MiFare Classic 1k).
//
// Solo logica pura (nessuna dipendenza da ESPHome, tranne mbedTLS per HKDF),
// cosi' si puo' compilare e provare anche su PC.
//
// Fonti: Bambu-Research-Group/RFID-Tag-Guide (layout blocchi, derivazione chiavi)
//        m0h31h31/3DPrint-Filament-RFID-Tool (NfcTagReader.kt / NfcTagProcessor.kt)
//
// Layout usato (blocchi assoluti, 16 byte, numeri little-endian):
//   blocco 1 (settore 0): byte 0-7  material variant id (es. "A00-K0")
//                         byte 8-15 material id        (es. "GFA00")  -> tray_info_idx
//   blocco 2 (settore 0): tipo base ("PLA")
//   blocco 4 (settore 1): tipo dettagliato ("PLA Basic")
//   blocco 5 (settore 1): byte 0-3 colore RGBA, 4-5 peso (g), 8.. diametro
//                         (float32 se i byte 12-15 sono zero, altrimenti float64)
//   blocco 6 (settore 1): 0-1 temp asciugatura, 2-3 ore asciugatura, 4-5 tipo piatto,
//                         6-7 temp piatto, 8-9 hotend MAX, 10-11 hotend MIN
// Le chiavi A dei 16 settori si derivano dall'UID con HKDF-SHA256
// (salt fisso, info "RFID-A\0"): chiave del settore i = byte [6i, 6i+6) dell'output.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "mbedtls/hkdf.h"
#include "mbedtls/md.h"

namespace esphome {
namespace nfc {
namespace bambu {

static const uint8_t HKDF_SALT[16] = {0x9a, 0x75, 0x9c, 0xf2, 0xc4, 0xf7, 0xca, 0xff,
                                      0x22, 0x2c, 0xb9, 0x76, 0x9b, 0x41, 0xbc, 0x96};
static const uint8_t HKDF_INFO_A[7] = {'R', 'F', 'I', 'D', '-', 'A', 0x00};
static const int SECTOR_COUNT = 16;
static const int KEY_LEN = 6;

// Deriva le 16 chiavi A (6 byte) dall'UID. Ritorna false se mbedTLS fallisce.
inline bool derive_keys_a(const uint8_t *uid, size_t uid_len, uint8_t keys[SECTOR_COUNT][KEY_LEN]) {
  uint8_t okm[SECTOR_COUNT * KEY_LEN];
  const mbedtls_md_info_t *md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if (md == nullptr)
    return false;
  if (mbedtls_hkdf(md, HKDF_SALT, sizeof(HKDF_SALT), uid, uid_len, HKDF_INFO_A, sizeof(HKDF_INFO_A), okm,
                   sizeof(okm)) != 0)
    return false;
  for (int s = 0; s < SECTOR_COUNT; s++)
    memcpy(keys[s], okm + s * KEY_LEN, KEY_LEN);
  return true;
}

struct BambuTag {
  std::string variant_id;     // es. "A00-K0"
  std::string material_id;    // es. "GFA00"
  std::string type;           // es. "PLA"
  std::string detailed_type;  // es. "PLA Basic"
  uint8_t rgba[4]{0, 0, 0, 0};
  uint16_t weight_g{0};
  float diameter_mm{0};
  uint16_t dry_temp{0};
  uint16_t dry_hours{0};
  uint16_t bed_temp{0};
  uint16_t hotend_max{0};
  uint16_t hotend_min{0};
};

inline uint16_t u16le(const uint8_t *b) { return (uint16_t) (b[0] | (b[1] << 8)); }

// Testo ASCII stampabile, senza padding finale 0x00/0xFF. Se non stampabile -> "".
inline std::string ascii_trim(const uint8_t *b, size_t n) {
  while (n > 0 && (b[n - 1] == 0x00 || b[n - 1] == 0xFF))
    n--;
  for (size_t i = 0; i < n; i++)
    if (b[i] < 0x20 || b[i] > 0x7E)
      return "";
  return std::string((const char *) b, n);
}

// Decodifica i blocchi 1, 2, 4, 5, 6. Ritorna false se il contenuto non sembra un tag Bambu valido.
inline bool parse_blocks(const uint8_t *b1, const uint8_t *b2, const uint8_t *b4, const uint8_t *b5,
                         const uint8_t *b6, BambuTag &out) {
  out.variant_id = ascii_trim(b1, 8);
  out.material_id = ascii_trim(b1 + 8, 8);
  out.type = ascii_trim(b2, 16);
  out.detailed_type = ascii_trim(b4, 16);
  memcpy(out.rgba, b5, 4);
  out.weight_g = u16le(b5 + 4);
  bool tail_zero = true;
  for (int i = 12; i < 16; i++)
    if (b5[i] != 0)
      tail_zero = false;
  if (tail_zero) {
    float f;
    memcpy(&f, b5 + 8, 4);  // ESP32 e' little-endian
    out.diameter_mm = f;
  } else {
    double d;
    memcpy(&d, b5 + 8, 8);
    out.diameter_mm = (float) d;
  }
  out.dry_temp = u16le(b6 + 0);
  out.dry_hours = u16le(b6 + 2);
  out.bed_temp = u16le(b6 + 6);
  out.hotend_max = u16le(b6 + 8);
  out.hotend_min = u16le(b6 + 10);

  // Controlli di sanita': tipo presente, temperature plausibili.
  if (out.type.empty())
    return false;
  if (out.hotend_max < 100 || out.hotend_max > 400 || out.hotend_min < 100 || out.hotend_min > out.hotend_max)
    return false;
  return true;
}

// Traduce il tag Bambu nel JSON OpenSpool (stesso formato dei tag NTAG scritti da OpenSpool),
// con in piu' i campi opzionali tray_info_idx e sub_brand letti dal tag.
inline std::string to_openspool_json(const BambuTag &t) {
  char buf[384];
  snprintf(buf, sizeof(buf),
           "{\"version\":\"1.0\",\"protocol\":\"openspool\",\"color_hex\":\"%02X%02X%02X%02X\","
           "\"type\":\"%s\",\"min_temp\":%u,\"max_temp\":%u,\"brand\":\"Bambu\","
           "\"tray_info_idx\":\"%s\",\"sub_brand\":\"%s\",\"source\":\"bambu_rfid\"}",
           t.rgba[0], t.rgba[1], t.rgba[2], t.rgba[3], t.type.c_str(), (unsigned) t.hotend_min,
           (unsigned) t.hotend_max, t.material_id.c_str(), t.detailed_type.c_str());
  return std::string(buf);
}

}  // namespace bambu
}  // namespace nfc
}  // namespace esphome
