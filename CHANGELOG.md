# CHANGELOG — OpenSpool fork con lettura tag Bambu Lab
Versione documento: v1.18 — 2026-12-04 01:01 (Europe/Rome)
File cronologico: si aggiungono voci datate in cima, non si cancella nulla.

## 2026-12-03 — v1.11 — Prove Wi-Fi con il FASTGate 7 (nessuna modifica al codice)
Cosa è cambiato, perché, prima/dopo: nessuna modifica al firmware nel repo. Registrate le prove: con ESPHome 2026.11.2 la scheda si associa a un hotspot del telefono (canale 6) ma non al FASTGate 7 (canale 10), né con il portale attivo né dopo il riavvio; ipotesi del punto di accesso smentita; `power_save_mode`, `enable_btm`, `enable_rrm` già ai valori utili (verificato nel codice generato), modifica annullata. Router: firmware `23.2.0638_FW_028_DGM434B`, hardware `DGM434BFWB`, driver 2,4 GHz `8.2.1.4`. Firmware di prova con credenziali incorporate creato fuori dal repo. Non provato: esito del firmware di prova, riavvio del router, canale 6 / 20 MHz / b-g-n.

## 2026-12-03 — v1.10 — Correzione dei log dei select e Wi-Fi associato con ESPHome 2026.11.2
Cosa è cambiato, perché, prima/dopo: prima (v1.09) nelle 12 righe `ESP_LOG*("%s", ...)` di `conf.d/filament.yaml` e `conf.d/automation.yaml` si passava a `%s` la std::string di `bambulabs::sel_state(...)` (comportamento indefinito; sul log dell'utente: `Unknown temperatures for ABS: H��?`, `Color ��?`); ora si passa `.c_str()`. Build OK 2026.11.2, flash 1.108.042 B (60,4 %). Verifica dell'utente (23:29): con il firmware 2026.11.2 il RC522 è riconosciuto (`VersionReg=0x88`) e il Wi-Fi si associa all'hotspot del telefono (`Auth Expired` al primo tentativo, `Connected` al secondo), mentre con la 2025.8.1 non si associava mai. Non provato: rete di casa FASTGate 7, MQTT, A1+BMCU, nuovo testo dei log, ricompilazione con 2025.8.1 dopo la correzione.

## 2026-12-03 — v1.09 — Porting a ESPHome 2026.11.2 (compatibile anche con 2025.8.1)
Cosa è cambiato, perché, prima/dopo: prima la configurazione compilava solo con ESPHome 2025.8.1 (versione del progetto originale); con la 2026.11.2 falliva. Ora compila con entrambe. Modifiche: `conf.d/led-external.yaml` (aggiunto l'effetto mancante 'Breathing Green'; `esphome::light::ESPColor` → `Color`); `firmware/bambu.h` (nuova `bambulabs::sel_state(id(x))`: usa `current_option()` se c'è, `.state` altrimenti); `conf.d/automation.yaml`, `filament.yaml`, `pn532_rfid-solo.yaml`, `rc522_rfid-solo.yaml` (circa 40 usi di `id(x).state` e `.state.c_str()` dei select `bambu_model`, `bambu_target_slot`, `filament_brand`, `filament_color`, `filament_type`, `filament_variant` sostituiti con `bambulabs::sel_state(...)`). Perché: l'utente ha chiesto perché si usasse una versione così vecchia e voleva provarne una nuova; il Wi-Fi della scheda non si associa nemmeno con un secondo router (`Connection timeout`, `Association Leave`, `Auth Leave`), quindi si prova uno stack Wi-Fi più recente. Misure: RC522 S2 mini con 2026.11.2: flash 1.108.042 B (60,4 %), RAM 129.560 B (75,3 %); con 2025.8.1: RC522 S2 mini 1.221.549 B (66,6 %), PN532 S2 mini 1.226.025 B (66,8 %). Non provato: su scheda; PN532 S2/S3/DevKitC con la 2026.11.2. Avviso residuo: `rgb_order` deprecato (rimozione 2027.3.0). Rollback: `git revert` del commit; o compilare con 2025.8.1.

## 2026-12-03 — v1.08 — Lettura tag Bambu verificata su hardware
Prova dell'utente (22:20:59, S2 mini + RC522): `Bambu tag: PETG (PETG Matte) id=GFG03 peso=1000g diametro=1.75mm`, UID `9E-7A-AD-96`, SAK 0x08, JSON `{"version":"1.0","protocol":"openspool","color_hex":"7F7E83FF","type":"PETG","min_temp":230,"max_temp":260,"brand":"Bambu","tray_info_idx":"GFG03","sub_brand":"PETG Matte","source":"bambu_rfid"}`. Prima: driver RC522, derivazione chiavi e layout dei blocchi provati solo su PC (blocchi sintetici). Ora: verificati su un tag Bambu vero (autenticazione settori 0 e 1, decodifica dei blocchi). Non verificato: MQTT verso la stampante, LED, A1+BMCU, tag NTAG, rimozione del tag, PN532.

## 2026-12-03 — v1.08 — improv-serial nella variante RC522 per S2 mini
Cosa è cambiato, perché, prima/dopo: `firmware/lolin_s2_mini_rc522.yaml` v1.02: `improv-serial` abilitato (era commentato). Perché: con 17 dBm la scheda continua a non associarsi al router Xiaomi (`Connection timeout`, `Association Leave`, `Auth Expired`, `Auth Leave`), quindi serve un modo di impostare il Wi-Fi via USB senza il punto di accesso. Misure: build OK, flash 1.213.085 → 1.220.177 B (66,5 %, +7.092 B). Non provato su scheda (da verificare che ESPHome Web offra l'impostazione del Wi-Fi con l'USB nativa dell'S2 mini). Rollback: ricommentare la riga `improv-serial`. CONTEXT v1.08 con ipotesi (telefono collegato al punto di accesso, router Wi-Fi 6/WPA3, credenziali) e prove diagnostiche.

## 2026-12-03 — v1.07 — Wi-Fi: potenza 17 dBm sulla variante RC522 per S2 mini
Cosa è cambiato, perché, prima/dopo: `firmware/lolin_s2_mini_rc522.yaml`: `wifi: output_power` da 10 a 17 dBm (riga precedente lasciata come commento datato). Perché: primo avvio dell'utente su hardware reale; la scheda vede la rete del router con segnale pieno ma l'associazione fallisce (`reason='Association Expired'`); la potenza di 10 dBm era ereditata dalla variante PN532 per un problema di scrittura che nel RC522 (sola lettura) non c'è. Misure: build OK, flash 1.213.081 → 1.213.085 B, RAM invariata, `set_output_power(17.0f)` presente nel codice generato. Non verificato: che il nuovo valore risolva l'associazione. `lolin_s2_mini.yaml` (PN532) non modificato. Rischio: possibili riavvii per brownout (in tal caso tornare a 10). Rollback: rimettere `output_power: 10`. CONTEXT v1.07 con le alternative lato router (WPA2 only, canale fisso, 20 MHz, niente Wi-Fi 6/WPA3 obbligatorio) e l'ipotesi `improv-serial`.

## 2026-12-03 — v1.06 — Schema di cablaggio visuale RC522 + S2 mini
Cosa è cambiato, perché, prima/dopo: prima il cablaggio era solo una tabella nel MANUAL (§3b); ora c'è anche uno schema visuale in stile Fritzing: `docs/cablaggio_rc522_s2mini_v1_00_20261203_2007.svg` (vettoriale, v1.00) e `docs/cablaggio_rc522_s2mini_v1_00_20261203_2007.png` (immagine). Perché: richiesta dell'utente. Nessuna modifica al firmware. Primo rendering con sovrapposizioni di testo, corrette e ricontrollate a vista. Limite: pin dell'S2 mini raggruppati nel disegno (sulla scheda sono sparsi, si cercano per etichetta); non è un file .fzz di Fritzing. Non provato su hardware reale. CONTEXT v1.06, MANUAL e CLAUDE.md aggiornati.

## 2026-12-03 — v1.05 — Lavoro portato su main
Cosa è cambiato, perché, prima/dopo: prima `origin/main` era a `c060a06` (progetto originale) e tutto il lavoro stava sul ramo `ccr-45e183f0-11ftg7` (commit `4cf0f72`); ora `main` e `origin/main` sono a `4cf0f72` (fast-forward + push, verificato con `git rev-parse`). Perché: l'utente ha clonato il repo e ha trovato solo `main`, senza manuale; ha chiesto di lavorare solo su `main`. Regola da ora: commit e push solo su `main`; il ramo `ccr-45e183f0-11ftg7` non si usa più. Nessun cambiamento al codice. CONTEXT passato a v1.05, CLAUDE.md aggiornato.
Rollback: `git revert` dei commit successivi a `4cf0f72` (il fast-forward non crea un commit di merge); per tornare a `c060a06` serve un force push, da fare solo su richiesta esplicita.

## 2026-11-30 — v1.04 — Supporto al lettore RC522 (MFRC522)
Cosa è cambiato, perché, prima/dopo:
1. NUOVO `firmware/components/rc522_nfc/` (v1.00): driver MFRC522 via SPI (reset/init, WUPA, anticollisione a cascata, CRC_A, MFAuthent, READ, HLTA), lettura tag Bambu (MiFare Classic) e NTAG con NDEF; eventi `on_tag`/`on_tag_removed` con la stessa firma del pn532. Prima: solo PN532 (il RC522 non è compatibile con il componente pn532 e il componente `rc522` di ESPHome legge solo l'UID). Ora: si può usare un RC522.
2. `firmware/components/pn532/bambu_tag.h` → `firmware/components/nfc/bambu_tag.h` (v1.01), namespace `esphome::pn532::bambu` → `esphome::nfc::bambu`; aggiornati `pn532_mifare_classic.cpp`, `test/bambu_tag_test.cpp`, `test/run_host_test.sh`. Perché: condividerlo tra i due lettori.
3. `firmware/common.yaml` diviso: `common_base.yaml` (parte comune, `external_components: [pn532, nfc, rc522_nfc]`), `common.yaml` (base + pn532, come prima), `common_rc522.yaml` (base + rc522), `openspool-mini-rc522.yaml`. Perché: evitare di duplicare oltre 100 righe.
4. NUOVI `firmware/conf.d/rc522_rfid-solo.yaml` (derivato da `pn532_rfid-solo.yaml`, senza pulsante "Write NFC", 1 MHz, 500 ms), `lolin_s2_mini_rc522.yaml`, `lolin_s3_mini_rc522.yaml`.
Misure (ESPHome 2025.8.1): S2 RC522 flash 1.213.081 B (66,1 %), RAM 37.168 B; S3 RC522 flash 1.239.982 B (67,6 %), RAM 39.684 B. Regressione PN532: S2 1.224.629 B (prima 1.224.625), S3 mini 1.254.134 B (prima 1.254.138), DevKitC 1.269.074 B (prima 1.268.918): tutte compilano. Test su PC di `bambu_tag.h`: TUTTI OK.
Non provato: nessun RC522 né tag reali; driver scritto a memoria da datasheet/libreria Arduino MFRC522, senza simulazione del chip. Sola lettura (niente scrittura tag). Nessuna variante RC522 della DevKitC a 4 lettori.
Rollback: `git revert` del commit; le build PN532 non dipendono dal nuovo componente.
Documenti: CONTEXT v1.04 (v1.03 sostituito, contenuto riportato per intero), MANUAL e CLAUDE.md aggiornati.

## 2026-11-28 — v1.03 — Compilazione per ESP32-S3
Nessuna modifica al codice. Compilate con ESPHome 2025.8.1: `lolin_s3_mini.yaml` OK (flash 1.254.138 B, 68,3 %; RAM 39.916 B, 12,2 %; 97 s) e `esp32-s3-devkitc-1.yaml` OK (flash 1.268.918 B, 69,2 %; RAM 40.324 B, 12,3 %; 97 s). Prima: compilata solo `lolin_s2_mini.yaml` (1.224.625 B). La DevKitC usa `openspool-ams.yaml` (4 lettori, slot fissi): legge i tag Bambu con gli stessi componenti ma `pn532_rfid-ams.yaml` non è stato modificato né provato e non usa il select "Target Slot". Nessuna scheda provata fisicamente. CONTEXT passato a v1.03.

## 2026-11-28 — v1.02 — Scelta dello slot per la BMCU
Cosa è cambiato, perché, prima/dopo:
1. `firmware/conf.d/bambu_printer.yaml`: nuovo select "Target Slot" (`External spool`, `Slot 1`-`Slot 4`, ripristinato dopo il riavvio). Prima: nessuna scelta. Ora: si sceglie dove inviare il filamento letto.
2. `firmware/bambu.h`: nuova `slot_to_ids()`: External spool → ams_id 255 / tray_id 254; Slot 1-4 → ams_id 0 / tray_id 0-3; altro → 255/254.
3. `firmware/conf.d/pn532_rfid-solo.yaml`: invio MQTT dopo la lettura con ams/tray dal select. Prima: fisso 255/254 (riga lasciata come commento datato). 
4. `firmware/conf.d/automation.yaml`: anche l'invio manuale dalla web UI usa lo slot scelto (prima fisso 255/254).
Perché: la BMCU è un clone di AMS Lite con 4 slot; con 255/254 il filamento andava sempre alla bobina esterna. 0 / 0-3 sono i valori già usati da `pn532_rfid-ams.yaml`.
Misure: flash 1.224.157 → 1.224.625 byte (+468), RAM invariata (37.232 byte); build OK. Prova ad hoc di `slot_to_ids` su PC: OK (casi: External spool, Slot 1-4, Slot 5, vuoto, Slot 0).
Errore incontrato: `current_option()` non esiste in ESPHome 2025.8.1 sul select template → usato `.state`.
Non provato: A1+BMCU reale (la BMCU potrebbe usare un ams_id diverso da 0). `pn532_rfid-ams.yaml` non modificato.
Rollback: `git revert` del commit; oppure rimettere `255, 254` nelle due posizioni commentate.
Documenti: CONTEXT passato a v1.02 (v1.01 sostituito: contenuto riportato per intero), MANUAL e CLAUDE.md aggiornati.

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
- 2026-12-04 v1.18: aggiunta la voce su LED a bordo e pulsante.
- 2026-12-04 v1.17: aggiunta la voce su LAN/Developer Mode e ricerca ESP come AMS.
- 2026-12-04 v1.16: aggiunta la voce sull'ambito del fork.
- 2026-12-04 v1.15: aggiunta la voce sul porting ripristinato.
- 2026-12-04 v1.14: aggiunta la voce sul ritorno al config flashato.
- 2026-12-04 v1.13: aggiunta la voce sull'identità del fork.
- 2026-12-04 v1.12: aggiunta la voce sul Wi-Fi risolto con il riavvio del router.
- 2026-12-03 v1.11: aggiunta la voce sulle prove Wi-Fi con il FASTGate 7.
- 2026-12-03 v1.10: aggiunta la voce sulla correzione dei log e sul Wi-Fi associato.
- 2026-12-03 v1.09: aggiunta la voce sul porting a ESPHome 2026.11.2.
- 2026-12-03 v1.08: aggiunta la voce su improv-serial.
- 2026-12-03 v1.07: aggiunta la voce sulla potenza Wi-Fi.
- 2026-12-03 v1.06: aggiunta la voce sullo schema di cablaggio.
- 2026-12-03 v1.05: aggiunta la voce sul passaggio a main.
- 2026-11-30 v1.04: aggiunta la voce sul RC522.
- 2026-11-28 19:35 v1.03: aggiunta la voce sulla compilazione S3.
- 2026-11-28 19:10 v1.02: aggiunta la voce sulla scelta dello slot.
- 2026-11-28 18:25 v1.01: il file era vuoto (0 byte) nel fork; creato con le voci sopra.
