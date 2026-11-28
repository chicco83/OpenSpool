# CHANGELOG — OpenSpool fork con lettura tag Bambu Lab
Versione documento: v1.01 — 2026-11-28 18:25 (Europe/Rome)
File cronologico: si aggiungono voci datate in cima, non si cancella nulla.

## 2026-11-28 — v1.01 — Lettura dei tag originali Bambu Lab (MiFare Classic 1k)
Cosa è cambiato, perché, prima/dopo:
1. NUOVO `firmware/components/pn532/bambu_tag.h` (v1.00). Prima: nessun codice per i tag Bambu (il progetto li dava "in progress"). Ora: derivazione delle 16 chiavi A con HKDF-SHA256 (salt `9a759cf2c4f7caff222cb9769b41bc96`, info `RFID-A\0`), decodifica dei blocchi 1, 2, 4, 5, 6 (variant id, material id, tipo, tipo dettagliato, colore RGBA, peso, diametro float32/float64, temperature) e conversione in JSON OpenSpool con in più `tray_info_idx`, `sub_brand`, `source`. Perché: il tag Bambu originale sulla bobina deve bastare, senza scrivere un tag OpenSpool per ogni bobina.
2. `firmware/components/pn532/pn532_mifare_classic.cpp` e `pn532.h`: aggiunta `PN532::read_bambu_tag_()`, chiamata per prima da `read_mifare_classic_tag_()`; se non è un tag Bambu si prosegue col percorso NDEF di prima (invariato). Il tag Bambu viene restituito come NDEF `application/json` sintetico, quindi `conf.d/pn532_rfid-solo.yaml` (LED, MQTT) non è stato toccato. Perché: zero modifiche alla logica già funzionante.
3. `firmware/bambu.h` (`generate_mqtt_payload`): prima `tray_info_idx = get_bambu_code(type, brand)` (tabella; riga lasciata come commento datato); ora usa `tray_info_idx` del JSON se presente, altrimenti la tabella; aggiunge `tray_sub_brands` se c'è `sub_brand`. Perché: il codice vero (es. `GFA00`) è nel blocco 1 del tag.
4. `firmware/common.yaml`: prima `external_components` commentato e annidato sotto `esp32:` (non funzionante); ora attivo a livello principale (`source: local`, `path: components`, `components: [pn532, nfc]`). Perché: senza, i componenti locali non vengono compilati.
5. NUOVI `firmware/test/bambu_tag_test.cpp`, `mbedtls_host_config.h`, `run_host_test.sh`: test su PC.
6. NUOVI documenti: `CLAUDE.md`, `CONTEXT_OPENSPOOL_BAMBU_v1_01_20261128_1825.md`, `MANUAL.md`, questo `CHANGELOG.md` (era vuoto).

Misure:
- `esphome compile lolin_s2_mini.yaml` (ESPHome 2025.8.1): prima flash 1.220.897 byte (66,5 %), RAM 37.232 byte (11,4 %); dopo flash 1.224.157 byte (66,7 %), RAM 37.232 byte (11,4 %): +3.260 byte di flash.
- Test su PC: TUTTI OK (UID `04A1B2C3` → chiave settore 0 `2235AEC2322C`, settore 1 `BF605B2807A0`; parsing di blocchi sintetici; float32/float64; tag non valido rifiutato).
Non provato: nessun tag Bambu reale, nessun PN532 reale, nessuna stampante A1/BMCU. Compilati solo i sorgenti per `lolin_s2_mini.yaml`.
Rollback: `git revert` del commit; oppure rimettere i commenti `external_components` in `common.yaml` e togliere la chiamata a `read_bambu_tag_()` all'inizio di `read_mifare_classic_tag_()`.

## 2026-11-28 — v1.00 — Ricerca iniziale
Nessun codice: contesto, layout dei tag Bambu, derivazione chiavi, piano (vedi CONTEXT, sezioni 1-12).

## Storico del documento
- 2026-11-28 18:25 v1.01: il file era vuoto (0 byte) nel fork; creato con le voci sopra.
