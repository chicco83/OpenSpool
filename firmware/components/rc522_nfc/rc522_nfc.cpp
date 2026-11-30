// rc522_nfc.cpp — v1.00 — 2026-11-30
#include "rc522_nfc.h"

#include "esphome/core/log.h"
#include "esphome/components/nfc/bambu_tag.h"

namespace esphome {
namespace rc522_nfc {

static const char *const TAG = "rc522_nfc";

// ---------------------------------------------------------------- accesso ai registri
uint8_t RC522Nfc::read_reg_(uint8_t reg) {
  this->enable();
  this->transfer_byte(0x80 | reg);  // bit 7 = lettura
  uint8_t v = this->transfer_byte(0x00);
  this->disable();
  return v;
}

void RC522Nfc::write_reg_(uint8_t reg, uint8_t value) {
  this->enable();
  this->transfer_byte(reg & 0x7E);  // bit 7 = scrittura
  this->transfer_byte(value);
  this->disable();
}

void RC522Nfc::set_bits_(uint8_t reg, uint8_t mask) { this->write_reg_(reg, this->read_reg_(reg) | mask); }
void RC522Nfc::clear_bits_(uint8_t reg, uint8_t mask) { this->write_reg_(reg, this->read_reg_(reg) & (~mask)); }

// ---------------------------------------------------------------- avvio
bool RC522Nfc::chip_init_() {
  if (this->reset_pin_ != nullptr) {
    this->reset_pin_->digital_write(false);
    delay(2);
    this->reset_pin_->digital_write(true);
    delay(50);
  }
  // Reset software e attesa che il chip esca dal power-down (bit 4 di CommandReg).
  this->write_reg_(COMMAND_REG, CMD_SOFT_RESET);
  uint32_t start = millis();
  while (this->read_reg_(COMMAND_REG) & 0x10) {
    if (millis() - start > 500)
      return false;
    delay(5);
  }
  // Timer: timeout automatico ~25 ms (TAuto, prescaler 0xA9, reload 1000).
  this->write_reg_(T_MODE_REG, 0x80);
  this->write_reg_(T_PRESCALER_REG, 0xA9);
  this->write_reg_(T_RELOAD_REG_H, 0x03);
  this->write_reg_(T_RELOAD_REG_L, 0xE8);
  this->write_reg_(TX_ASK_REG, 0x40);  // modulazione ASK 100 %
  this->write_reg_(MODE_REG, 0x3D);    // CRC preset 0x6363 (ISO 14443-3 tipo A)
  this->write_reg_(RF_CFG_REG, 0x70);  // guadagno ricevitore massimo (48 dB)
  this->set_bits_(TX_CONTROL_REG, 0x03);  // antenna ON (TX1 e TX2)
  return true;
}

void RC522Nfc::setup() {
  this->spi_setup();
  if (this->reset_pin_ != nullptr) {
    this->reset_pin_->setup();
  }
  this->chip_ok_ = this->chip_init_();
  uint8_t v = this->read_reg_(VERSION_REG);
  // Versioni note: 0x91 = v1.0, 0x92 = v2.0, 0x88 = clone FM17522. 0x00 / 0xFF = nessuna risposta.
  if (!this->chip_ok_ || v == 0x00 || v == 0xFF) {
    ESP_LOGE(TAG, "RC522 non risponde (VersionReg=0x%02X): controllare cablaggio SPI, 3V3 e RST", v);
    this->mark_failed();
    return;
  }
  ESP_LOGI(TAG, "RC522 trovato, VersionReg=0x%02X", v);
}

void RC522Nfc::dump_config() {
  ESP_LOGCONFIG(TAG, "RC522 (rc522_nfc):");
  LOG_PIN("  CS Pin: ", this->cs_);
  LOG_PIN("  Reset Pin: ", this->reset_pin_);
  LOG_UPDATE_INTERVAL(this);
  if (this->is_failed()) {
    ESP_LOGE(TAG, "  Comunicazione con il chip fallita");
  }
}

// ---------------------------------------------------------------- CRC e trasmissione
bool RC522Nfc::calc_crc_(const uint8_t *data, uint8_t len, uint8_t out[2]) {
  this->write_reg_(COMMAND_REG, CMD_IDLE);
  this->write_reg_(DIV_IRQ_REG, 0x04);   // azzera CRCIRq
  this->write_reg_(FIFO_LEVEL_REG, 0x80);  // svuota FIFO
  for (uint8_t i = 0; i < len; i++)
    this->write_reg_(FIFO_DATA_REG, data[i]);
  this->write_reg_(COMMAND_REG, CMD_CALC_CRC);
  uint32_t start = millis();
  while (!(this->read_reg_(DIV_IRQ_REG) & 0x04)) {
    if (millis() - start > 90)
      return false;
  }
  this->write_reg_(COMMAND_REG, CMD_IDLE);
  out[0] = this->read_reg_(CRC_RESULT_REG_L);
  out[1] = this->read_reg_(CRC_RESULT_REG_H);
  return true;
}

bool RC522Nfc::transceive_(const std::vector<uint8_t> &tx, std::vector<uint8_t> &rx, uint8_t tx_last_bits,
                           uint8_t command, uint8_t wait_irq) {
  this->write_reg_(COMMAND_REG, CMD_IDLE);
  this->write_reg_(COM_IRQ_REG, 0x7F);     // azzera tutti gli interrupt
  this->write_reg_(FIFO_LEVEL_REG, 0x80);  // svuota FIFO
  for (uint8_t b : tx)
    this->write_reg_(FIFO_DATA_REG, b);
  this->write_reg_(BIT_FRAMING_REG, tx_last_bits & 0x07);
  this->write_reg_(COMMAND_REG, command);
  if (command == CMD_TRANSCEIVE)
    this->set_bits_(BIT_FRAMING_REG, 0x80);  // StartSend

  uint32_t start = millis();
  while (true) {
    uint8_t n = this->read_reg_(COM_IRQ_REG);
    if (n & wait_irq)
      break;
    if (n & 0x01)  // TimerIRq: nessuna risposta
      return false;
    if (millis() - start > 40)
      return false;
  }
  if (this->read_reg_(ERROR_REG) & 0x13)  // BufferOvfl | ParityErr | ProtocolErr
    return false;
  if (this->read_reg_(ERROR_REG) & 0x08)  // CollErr
    return false;

  rx.clear();
  uint8_t n = this->read_reg_(FIFO_LEVEL_REG);
  for (uint8_t i = 0; i < n; i++)
    rx.push_back(this->read_reg_(FIFO_DATA_REG));
  return true;
}

// ---------------------------------------------------------------- ISO 14443-3 tipo A
bool RC522Nfc::request_(bool wake_halted, uint8_t atqa[2]) {
  this->clear_bits_(COLL_REG, 0x80);  // ValuesAfterColl: i bit dopo la collisione sono letti come 0
  std::vector<uint8_t> rx;
  if (!this->transceive_({(uint8_t) (wake_halted ? 0x52 : 0x26)}, rx, 7) || rx.size() != 2)
    return false;
  atqa[0] = rx[0];
  atqa[1] = rx[1];
  return true;
}

// Anticollisione + selezione fino a 3 livelli a cascata (UID da 4, 7 o 10 byte).
// Funziona con UN solo tag nel campo: con piu' tag la collisione fa fallire la lettura.
bool RC522Nfc::select_(std::vector<uint8_t> &uid, uint8_t &sak) {
  static const uint8_t SEL[3] = {0x93, 0x95, 0x97};
  uid.clear();
  this->clear_bits_(COLL_REG, 0x80);
  for (int level = 0; level < 3; level++) {
    std::vector<uint8_t> rx;
    if (!this->transceive_({SEL[level], 0x20}, rx) || rx.size() != 5)
      return false;
    if ((rx[0] ^ rx[1] ^ rx[2] ^ rx[3]) != rx[4])  // controllo BCC
      return false;
    std::vector<uint8_t> frame = {SEL[level], 0x70, rx[0], rx[1], rx[2], rx[3], rx[4]};
    uint8_t crc[2];
    if (!this->calc_crc_(frame.data(), frame.size(), crc))
      return false;
    frame.push_back(crc[0]);
    frame.push_back(crc[1]);
    std::vector<uint8_t> sak_rx;
    if (!this->transceive_(frame, sak_rx) || sak_rx.size() != 3)
      return false;
    sak = sak_rx[0];
    if (rx[0] == 0x88) {  // byte "cascade tag": gli altri 3 sono UID, l'UID continua al livello dopo
      uid.insert(uid.end(), rx.begin() + 1, rx.begin() + 4);
      continue;
    }
    uid.insert(uid.end(), rx.begin(), rx.begin() + 4);
    return true;
  }
  return false;
}

void RC522Nfc::halt_() {
  uint8_t frame[4] = {0x50, 0x00, 0, 0};
  uint8_t crc[2];
  if (!this->calc_crc_(frame, 2, crc))
    return;
  frame[2] = crc[0];
  frame[3] = crc[1];
  std::vector<uint8_t> rx;
  // HLTA non ha risposta: un timeout e' l'esito normale.
  this->transceive_({frame[0], frame[1], frame[2], frame[3]}, rx);
}

void RC522Nfc::stop_crypto_() { this->clear_bits_(STATUS2_REG, 0x08); }

// ---------------------------------------------------------------- MiFare
bool RC522Nfc::auth_block_(uint8_t block, const uint8_t key[6], const std::vector<uint8_t> &uid) {
  std::vector<uint8_t> tx = {0x60, block};  // 0x60 = autenticazione con chiave A
  tx.insert(tx.end(), key, key + 6);
  tx.insert(tx.end(), uid.end() - 4, uid.end());  // ultimi 4 byte dell'UID
  std::vector<uint8_t> rx;
  if (!this->transceive_(tx, rx, 0, CMD_MF_AUTHENT, 0x10))
    return false;
  return (this->read_reg_(STATUS2_REG) & 0x08) != 0;  // MFCrypto1On
}

bool RC522Nfc::read_block_(uint8_t block, uint8_t out[16]) {
  uint8_t cmd[4] = {0x30, block, 0, 0};
  uint8_t crc[2];
  if (!this->calc_crc_(cmd, 2, crc))
    return false;
  cmd[2] = crc[0];
  cmd[3] = crc[1];
  std::vector<uint8_t> rx;
  if (!this->transceive_({cmd[0], cmd[1], cmd[2], cmd[3]}, rx) || rx.size() != 18)
    return false;
  uint8_t check[2];
  if (!this->calc_crc_(rx.data(), 16, check) || check[0] != rx[16] || check[1] != rx[17])
    return false;
  memcpy(out, rx.data(), 16);
  return true;
}

// Tag originale Bambu Lab: stessa logica di PN532::read_bambu_tag_ (settori 0 e 1).
std::unique_ptr<nfc::NfcTag> RC522Nfc::read_bambu_tag_(std::vector<uint8_t> &uid) {
  uint8_t keys[nfc::bambu::SECTOR_COUNT][nfc::bambu::KEY_LEN];
  if (!nfc::bambu::derive_keys_a(uid.data(), uid.size(), keys)) {
    ESP_LOGE(TAG, "Bambu: derivazione chiavi fallita");
    return nullptr;
  }
  uint8_t b1[16], b2[16], b4[16], b5[16], b6[16];
  if (!this->auth_block_(0, keys[0], uid)) {
    ESP_LOGD(TAG, "Bambu: autenticazione settore 0 fallita (non e' un tag Bambu)");
    return nullptr;
  }
  if (!this->read_block_(1, b1) || !this->read_block_(2, b2)) {
    ESP_LOGW(TAG, "Bambu: lettura blocchi 1/2 fallita");
    return nullptr;
  }
  if (!this->auth_block_(4, keys[1], uid)) {
    ESP_LOGW(TAG, "Bambu: autenticazione settore 1 fallita");
    return nullptr;
  }
  if (!this->read_block_(4, b4) || !this->read_block_(5, b5) || !this->read_block_(6, b6)) {
    ESP_LOGW(TAG, "Bambu: lettura blocchi 4/5/6 fallita");
    return nullptr;
  }
  nfc::bambu::BambuTag bt;
  if (!nfc::bambu::parse_blocks(b1, b2, b4, b5, b6, bt)) {
    ESP_LOGW(TAG, "Bambu: contenuto del tag non valido");
    return nullptr;
  }
  ESP_LOGI(TAG, "Bambu tag: %s (%s) id=%s peso=%ug diametro=%.2fmm", bt.type.c_str(), bt.detailed_type.c_str(),
           bt.material_id.c_str(), (unsigned) bt.weight_g, bt.diameter_mm);

  auto message = make_unique<nfc::NdefMessage>();
  auto record = make_unique<nfc::NdefRecord>();
  record->set_tnf(nfc::TNF_MIME_MEDIA);
  record->set_type("application/json");
  record->set_payload(nfc::bambu::to_openspool_json(bt));
  message->add_record(std::move(record));
  return make_unique<nfc::NfcTag>(uid, nfc::MIFARE_CLASSIC, std::move(message));
}

// ---------------------------------------------------------------- NTAG / Ultralight (tag OpenSpool)
std::unique_ptr<nfc::NfcTag> RC522Nfc::read_ntag_(std::vector<uint8_t> &uid) {
  uint8_t chunk[16];
  // La READ restituisce 4 pagine (16 byte). Pagina 3 = capability container (CC).
  if (!this->read_block_(3, chunk)) {
    ESP_LOGW(TAG, "NTAG: lettura CC fallita");
    return nullptr;
  }
  if (chunk[0] != 0xE1) {  // magic number NDEF
    ESP_LOGD(TAG, "NTAG: CC senza NDEF (0x%02X)", chunk[0]);
    return make_unique<nfc::NfcTag>(uid, nfc::NFC_FORUM_TYPE_2);
  }
  uint16_t data_bytes = chunk[2] * 8;  // dimensione area dati
  std::vector<uint8_t> data(chunk + 4, chunk + 16);  // pagine 4-6
  uint8_t page = 7;
  const uint8_t max_page = 4 + data_bytes / 4;

  // Cerca il TLV NDEF (0x03) e legge finche' ha tutti i byte del messaggio.
  auto need_more = [&](size_t want) {
    while (data.size() < want && page < max_page) {
      if (!this->read_block_(page, chunk))
        return false;
      data.insert(data.end(), chunk, chunk + 16);
      page += 4;
    }
    return data.size() >= want;
  };
  size_t i = 0;
  while (true) {
    if (!need_more(i + 2))
      return make_unique<nfc::NfcTag>(uid, nfc::NFC_FORUM_TYPE_2);
    uint8_t t = data[i];
    if (t == 0x00) {  // NULL TLV
      i++;
      continue;
    }
    if (t == 0xFE)  // terminatore
      return make_unique<nfc::NfcTag>(uid, nfc::NFC_FORUM_TYPE_2);
    size_t len, hdr;
    if (data[i + 1] == 0xFF) {
      if (!need_more(i + 4))
        return nullptr;
      len = (data[i + 2] << 8) | data[i + 3];
      hdr = 4;
    } else {
      len = data[i + 1];
      hdr = 2;
    }
    if (t != 0x03) {  // altro TLV: salta
      i += hdr + len;
      continue;
    }
    if (len == 0 || len > 480 || !need_more(i + hdr + len)) {
      ESP_LOGW(TAG, "NTAG: messaggio NDEF non leggibile (len=%u)", (unsigned) len);
      return make_unique<nfc::NfcTag>(uid, nfc::NFC_FORUM_TYPE_2);
    }
    std::vector<uint8_t> ndef(data.begin() + i + hdr, data.begin() + i + hdr + len);
    return make_unique<nfc::NfcTag>(uid, nfc::NFC_FORUM_TYPE_2, ndef);
  }
}

std::unique_ptr<nfc::NfcTag> RC522Nfc::read_tag_(std::vector<uint8_t> &uid, uint8_t sak) {
  if (sak == 0x08 || sak == 0x18 || sak == 0x09 || sak == 0x88) {  // MiFare Classic 1K/4K/Mini
    auto t = this->read_bambu_tag_(uid);
    if (t)
      return t;
    return make_unique<nfc::NfcTag>(uid, nfc::MIFARE_CLASSIC);
  }
  if (sak == 0x00)  // Ultralight / NTAG
    return this->read_ntag_(uid);
  return make_unique<nfc::NfcTag>(uid);
}

// ---------------------------------------------------------------- ciclo principale
// Ogni update(): cerca un tag (WUPA, risponde anche a un tag messo in HALT), lo seleziona; se l'UID e'
// nuovo lo legge e fa partire on_tag. Dopo ogni contatto il tag viene messo in HALT: cosi' la
// presenza si controlla di nuovo con WUPA e la rimozione (2 mancate risposte) fa partire on_tag_removed.
void RC522Nfc::update() {
  if (this->is_failed())
    return;

  uint8_t atqa[2];
  std::vector<uint8_t> uid;
  uint8_t sak = 0;
  bool found = this->request_(true, atqa) && this->select_(uid, sak);

  if (!found) {
    this->stop_crypto_();
    if (!this->current_uid_.empty() && ++this->misses_ >= 2) {
      auto tag = make_unique<nfc::NfcTag>(this->current_uid_);
      for (auto *trigger : this->triggers_ontagremoved_)
        trigger->process(tag);
      this->current_uid_.clear();
      this->misses_ = 0;
    }
    return;
  }
  this->misses_ = 0;

  if (uid == this->current_uid_) {  // stesso tag di prima: nulla da fare
    this->halt_();
    return;
  }

  this->current_uid_ = uid;
  auto tag = this->read_tag_(uid, sak);
  this->stop_crypto_();
  this->halt_();
  if (!tag)
    tag = make_unique<nfc::NfcTag>(uid);
  ESP_LOGD(TAG, "Nuovo tag '%s' (SAK 0x%02X)", nfc::format_uid(uid).c_str(), sak);
  for (auto *trigger : this->triggers_ontag_)
    trigger->process(tag);
}

}  // namespace rc522_nfc
}  // namespace esphome
