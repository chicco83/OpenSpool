# MANUAL — OpenSpool con lettura tag Bambu Lab
Versione: v1.18 — 2026-12-04 01:01 (Europe/Rome)
Stato: lettura di un tag Bambu **verificata su hardware reale** (RC522 + S2 mini, 2026-12-03); invio MQTT alla stampante, scelta dello slot sulla BMCU, PN532 e tag NTAG **non ancora provati**.

## 1. A cosa serve
Il lettore OpenSpool (ESP32 + PN532) legge anche i tag RFID originali sulle bobine Bambu Lab e manda alla stampante tipo, colore, temperature e codice filamento via MQTT, come già faceva con i tag OpenSpool (NTAG215/216). Scritto per una Bambu Lab A1 con BMCU (clone AMS Lite): la BMCU non verifica la firma RSA dei tag, quindi basta leggere i dati in chiaro.

## 2. Cosa serve
- Lettore: ESP32-S2/S3 + PN532 (modalità SPI), come da documentazione OpenSpool in `docs/` e `hardware/`.
- Stampante Bambu con **LAN Mode + Developer Mode** attivi (firmware 1.08.05 o successivo): senza, OpenSpool non comunica.
- IP, codice di accesso LAN e numero di serie della stampante inseriti dall'interfaccia web del lettore.
- ESPHome **2025.8.1** (stessa versione della CI) per compilare. Con Python 3.13 l'installazione di ESPHome fallisce: usare Python 3.12 (`uv venv -p 3.12 esp && . esp/bin/activate && uv pip install esphome==2025.8.1`).

## 3. Compilare e caricare
```
cd firmware
esphome config lolin_s2_mini.yaml      # controllo
esphome compile lolin_s2_mini.yaml     # compila
make lolin_s2_mini USB_ADDRESS=/dev/ttyACM0   # carica via USB e apre i log
```
Altre schede: `esphome compile lolin_s3_mini.yaml` (S3 mini, lettore singolo, stesse funzioni del S2) e `esphome compile esp32-s3-devkitc-1.yaml` (DevKitC, 4 lettori con slot fissi, senza select "Target Slot"). Tutte e tre compilano (2026-11-28); nessuna provata su scheda.

## 3b. Usare un lettore RC522 invece del PN532
Il RC522 si usa con le schede `lolin_s2_mini_rc522.yaml` (ESP32-S2 mini) o `lolin_s3_mini_rc522.yaml` (ESP32-S3 mini):
```
cd firmware
esphome compile lolin_s2_mini_rc522.yaml     # oppure lolin_s3_mini_rc522.yaml
```
Schema visuale (stile Fritzing): `docs/cablaggio_rc522_s2mini_v1_00_20261203_2007.svg` (vettoriale) e `docs/cablaggio_rc522_s2mini_v1_00_20261203_2007.png` (immagine).
Cablaggio (alimentazione 3,3 V, mai 5 V):
| RC522 | S2 mini | S3 mini |
|---|---|---|
| SDA (SS) | GPIO34 | GPIO34 |
| SCK | GPIO36 | GPIO38 |
| MOSI | GPIO35 | GPIO36 |
| MISO | GPIO37 | GPIO44 |
| 3.3V | 3V3 | 3V3 |
| GND | GND | GND |
| RST | 3V3 (reset software) oppure un GPIO + `reset_pin:` in `conf.d/rc522_rfid-solo.yaml` | idem |
| IRQ | non collegato | non collegato |
Funzioni identiche al PN532 per la lettura (tag Bambu e tag NTAG OpenSpool, select "Target Slot", MQTT). Differenze: solo lettura (niente pulsante "Write NFC"), il campo del RC522 è corto (avvicinare il tag a circa 3 cm), un solo tag alla volta. All'avvio il log deve dire `RC522 trovato, VersionReg=0x92` (valori validi 0x91, 0x92, 0x88); se dice `RC522 non risponde` controllare cablaggio e alimentazione. Non ancora provato su hardware.

## 3c. Primo avvio e Wi-Fi
1. Collegati alla rete Wi-Fi "OpenSpool" (senza password) e apri `http://192.168.4.1` (con `http://`, non `https`).
2. Scegli la tua rete a 2,4 GHz (l'ESP32-S2 non usa il 5 GHz), inserisci la password e salva: la scheda si riavvia e la rete OpenSpool sparisce.
3. Ricollegati alla tua rete e apri la pagina della scheda (IP dal router, oppure `http://openspool-xxxxxx.local`).
4. Se la rete OpenSpool non sparisce, la scheda non riesce a collegarsi al router. Dal log (ESPHome Web, "Logs") cerca la riga `reason=`: `Association Expired` = il router non risponde (provare la potenza Wi-Fi più alta, già a 17 dBm nella variante RC522 S2 mini dal 2026-12-03, e le impostazioni del router: WPA2-PSK AES, canale fisso 1-11, 20 MHz, niente Wi-Fi 6 e niente WPA3 obbligatorio sul 2,4 GHz); un errore di autenticazione = password errata.

### Impostare il Wi-Fi via USB (improv-serial, variante RC522 S2 mini)
Con la scheda collegata via USB apri `web.esphome.io` (Chrome o Edge), scegli "Connect" e la porta della scheda: se il firmware lo supporta compare l'impostazione del Wi-Fi (nome rete a 2,4 GHz e password), senza usare il punto di accesso "OpenSpool". Non ancora provato su scheda. Prova alternativa per capire se il problema è il router: crea un hotspot a 2,4 GHz dal telefono e collega la scheda a quello.

### Schede supportate dal fork
Il fork supporta e compila solo `firmware/lolin_s2_mini_rc522.yaml` (RC522 + Lolin S2 mini). Le altre varianti (PN532, S3 mini RC522, DevKitC) restano nel repository ma non sono mantenute né ricompilate dopo il porting a ESPHome 2026.11.2.

### Versioni di ESPHome
Compila con ESPHome **2026.11.2** (porting del 2026-12-03, Python 3.12): `cd firmware && esphome compile lolin_s2_mini_rc522.yaml`. Il progetto originale usava la 2025.8.1: la configurazione compila anche con quella (verificato il 2026-12-03 sui commit del porting, non ricontrollato dopo l'identità del fork). Se cambi versione, cancella prima `firmware/.esphome/build/openspool`, altrimenti la compilazione fallisce.

### Se la scheda non si associa al router
Se nel log compaiono `Association Expired`, `Connection timeout` o `Association Leave` con un segnale buono e la password è giusta, **riavvia il router** (spegnilo e riaccendilo): nel caso dell'utente (Fastweb Seven, acceso da 14 giorni) il Wi-Fi si è collegato subito dopo. Se persiste, sul Seven usa "Avanzate > Rete Wi-Fi > Rete compatibile" o "Rete personalizzata" per il 2,4 GHz.

### Pulsante e LED della scheda (non ancora provati su scheda)
- Pulsante BOOT della S2 mini: tocco breve = slot di destinazione successivo (External spool, Slot 1, 2, 3, 4, poi da capo); tenuto premuto 10 s = cancella il Wi-Fi e riavvia.
- LED a bordo (GPIO15): dopo il cambio slot lampeggia n volte per Slot n, una volta lunga per External spool; tag valido = acceso fisso 1,5 s; tag non riconosciuto = 5 lampeggi rapidi. Se il LED non si accende, la polarità potrebbe essere invertita (`inverted: true` in `conf.d/onboard_led.yaml`).
- Il cambio slot non invia nulla alla stampante: i dati partono solo alla lettura di una bobina.

## 4. Uso
1. Avvicinare la bobina Bambu al PN532.
2. Nei log compare `Bambu tag: PLA (PLA Basic) id=GFA00 peso=1000g diametro=1.75mm`.
3. Il LED diventa verde e il campo "NFC Raw Data" nella web UI mostra il JSON OpenSpool equivalente, per esempio:
   `{"version":"1.0","protocol":"openspool","color_hex":"FF6A13FF","type":"PLA","min_temp":190,"max_temp":230,"brand":"Bambu","tray_info_idx":"GFA00","sub_brand":"PLA Basic","source":"bambu_rfid"}`
4. Il lettore pubblica su `device/<seriale>/request` il comando `ams_filament_setting` verso lo slot scelto nel menu **"Target Slot"** della web UI (gruppo Printer settings): `External spool` = ams_id 255 / tray_id 254 (bobina esterna); `Slot 1`-`Slot 4` = ams_id 0 / tray_id 0-3 (slot della BMCU/AMS Lite). La scelta resta salvata dopo il riavvio.
   - Per la BMCU: carica la bobina nello slot N, seleziona "Slot N", avvicina il tag. Lo slot si sceglie a mano prima di ogni lettura.
   - Lo stesso slot vale per il pulsante manuale che invia il filamento impostato nella web UI.
   - Se la stampante non aggiorna lo slot: la BMCU potrebbe usare un ams_id diverso da 0; controllare l'ams_id nei messaggi `report` della stampante.
5. Tag non Bambu (NTAG OpenSpool) funzionano come prima.

## 5. Come funziona (per chi modifica)
- `firmware/components/nfc/bambu_tag.h` (condiviso PN532/RC522): HKDF-SHA256 dall'UID → 16 chiavi A (6 byte; chiave del settore i = byte [6i, 6i+6)); decodifica dei blocchi: 1 = variant id (8 byte) + material id (8 byte), 2 = tipo, 4 = tipo dettagliato, 5 = colore RGBA (4) + peso g (2, LE) + diametro (da byte 8: float32 se i byte 12-15 sono zero, altrimenti float64), 6 = asciugatura °C (0-1), ore (2-3), tipo piatto (4-5), piatto °C (6-7), hotend MAX (8-9), hotend MIN (10-11).
- `pn532_mifare_classic.cpp`: `read_bambu_tag_()` autentica i settori 0 e 1 e legge i blocchi; il risultato è un NDEF `application/json` sintetico, così `conf.d/pn532_rfid-solo.yaml` non cambia.
- `bambu.h`: usa `tray_info_idx` del tag (altrimenti la tabella) e `tray_sub_brands`; `slot_to_ids()` traduce il select "Target Slot" in ams_id/tray_id.
- `common_base.yaml`: parte comune e `external_components` locali `pn532`, `nfc`, `rc522_nfc`; `common.yaml` = base + PN532, `common_rc522.yaml` = base + RC522.
- `components/rc522_nfc/`: driver MFRC522 (SPI) con gli stessi eventi `on_tag`/`on_tag_removed` del pn532; usa `components/nfc/bambu_tag.h` per i tag Bambu.

## 6. Test su PC
`sh firmware/test/run_host_test.sh` (dopo una prima compilazione ESPHome, che scarica mbedTLS). Atteso: `TUTTI OK`. Il test usa blocchi sintetici: non sostituisce la prova con un tag vero.

## 7. Limiti noti
- Lo slot BMCU si sceglie a mano (nessuna rilevazione automatica); ams_id 0 / tray_id 0-3 non verificato sulla BMCU reale. `pn532_rfid-ams.yaml` (più lettori) non usa il select.
- Nessuna scrittura sui tag Bambu; la firma RSA non viene letta né simulata.
- Colori multipli (blocco 16) e data di produzione non letti.
- Una bobina con tag danneggiato o contenuto non plausibile (hotend fuori da 100-400 °C, tipo vuoto) viene ignorata con un warning nei log.
- Se l'autenticazione del settore 0 fallisce con un tag Bambu vero: controllare collegamento PN532, UID a 4 byte, e provare lo stesso tag con l'app m0h31h31/3DPrint-Filament-RFID-Tool.

## 8. Alternativa immediata
Leggere il tag con l'app m0h31h31 e scrivere un adesivo NTAG215 in formato OpenSpool.

## Storico modifiche
- 2026-12-04 01:01 — v1.18: aggiunto "Pulsante e LED della scheda" nel §3c. Prima: slot solo da pagina web. Ora: anche pulsante BOOT e LED GPIO15 (non provati).
- 2026-12-04 00:20 — v1.17: versione allineata al CONTEXT; promemoria per l'uso: con firmware A1 precedente a 1.08.05 basta la LAN Mode, dalla 1.08.05 serve anche la Developer Mode (verificare la versione della stampante).
- 2026-12-04 00:18 — v1.16: aggiunto "Schede supportate dal fork" nel §3c. Prima: nessuna indicazione. Ora: solo RC522 + S2 mini mantenuta.
- 2026-12-04 00:15 — v1.15: "Versioni di ESPHome" riportato alla 2026.11.2. Prima (v1.14): solo 2025.8.1, 2026.11.2 non compilava. Ora: 2026.11.2 (porting ripristinato su richiesta dell'utente).
- 2026-12-04 00:12 — v1.14: "Versioni di ESPHome" riscritto. Prima: la 2026.11.2 compilava ed era consigliata per l'S2 mini. Ora: solo la 2025.8.1 (porting tolto dal codice su richiesta dell'utente, resta nella cronologia git). Perché: ritorno al config flashato (17 dBm + improv-serial).
- 2026-12-04 00:08 — v1.13: il firmware si presenta come progetto `chicco83.openspool` versione `1.21.2-bambu.1` (prima `spuder.openspool` `1.21.2`); nessun cambio d'uso.
- 2026-12-04 00:05 — v1.12: aggiunto il sottoparagrafo "Se la scheda non si associa al router" nel §3c. Prima: solo impostazioni del router. Ora: prima di tutto riavviare il router.
- 2026-12-03 23:59 — v1.11: nessuna modifica al contenuto operativo; solo versione allineata al CONTEXT v1.11 (prove Wi-Fi con il FASTGate 7 registrate nel CONTEXT e nel CHANGELOG).
- 2026-12-03 23:32 — v1.10: nel sottoparagrafo "Versioni di ESPHome" aggiunto l'esito su scheda. Prima: 2026.11.2 non provata. Ora: Wi-Fi associato su hotspot con la 2026.11.2.
- 2026-12-03 23:24 — v1.09: aggiunto il sottoparagrafo "Versioni di ESPHome" nel §3c. Prima: solo 2025.8.1. Ora: anche 2026.11.2 (non provata su scheda).
- 2026-12-03 22:22 — v1.08: aggiunto il sottoparagrafo "Impostare il Wi-Fi via USB" nel §3c. Prima: solo punto di accesso. Ora: anche improv-serial (non provato).
- 2026-12-03 22:11 — v1.07: aggiunto il §3c (primo avvio e Wi-Fi). Prima: nessuna guida al primo avvio. Ora: procedura e diagnosi `Association Expired`.
- 2026-12-03 20:07 — v1.06: nel §3b aggiunto il riferimento allo schema visuale in `docs/`. Prima: solo tabella. Ora: tabella + schema SVG/PNG.
- 2026-11-30 12:44 — v1.04: aggiunta la sezione 3b (RC522) e aggiornato §5. Prima: solo PN532. Ora: anche RC522 (sola lettura). `bambu_tag.h` spostato in `components/nfc/`.
- 2026-11-28 19:35 — v1.03: §3 aggiornato, compilate anche le due schede ESP32-S3. Prima: indicate come non compilate. Ora: compilano.
- 2026-11-28 19:10 — v1.02: aggiunto il select "Target Slot" (§4) e aggiornati §5 e §7. Prima: invio sempre alla bobina esterna 255/254. Ora: bobina esterna o slot 1-4. Perché: uso con la BMCU.
- 2026-11-28 18:25 — v1.01: creazione. Prima: nessun manuale. Ora: uso, compilazione, funzionamento, test, limiti. Perché: richiesta di tenere CONTEXT, CHANGELOG, MANUAL aggiornati.
