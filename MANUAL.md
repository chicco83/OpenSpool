# MANUAL — OpenSpool con lettura tag Bambu Lab
Versione: v1.03 — 2026-11-28 19:35 (Europe/Rome)
Stato: lettura tag Bambu e scelta dello slot implementate e compilate, **non ancora provate su hardware reale**.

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
- `firmware/components/pn532/bambu_tag.h`: HKDF-SHA256 dall'UID → 16 chiavi A (6 byte; chiave del settore i = byte [6i, 6i+6)); decodifica dei blocchi: 1 = variant id (8 byte) + material id (8 byte), 2 = tipo, 4 = tipo dettagliato, 5 = colore RGBA (4) + peso g (2, LE) + diametro (da byte 8: float32 se i byte 12-15 sono zero, altrimenti float64), 6 = asciugatura °C (0-1), ore (2-3), tipo piatto (4-5), piatto °C (6-7), hotend MAX (8-9), hotend MIN (10-11).
- `pn532_mifare_classic.cpp`: `read_bambu_tag_()` autentica i settori 0 e 1 e legge i blocchi; il risultato è un NDEF `application/json` sintetico, così `conf.d/pn532_rfid-solo.yaml` non cambia.
- `bambu.h`: usa `tray_info_idx` del tag (altrimenti la tabella) e `tray_sub_brands`; `slot_to_ids()` traduce il select "Target Slot" in ams_id/tray_id.
- `common.yaml`: `external_components` locali `pn532` e `nfc`.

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
- 2026-11-28 19:35 — v1.03: §3 aggiornato, compilate anche le due schede ESP32-S3. Prima: indicate come non compilate. Ora: compilano.
- 2026-11-28 19:10 — v1.02: aggiunto il select "Target Slot" (§4) e aggiornati §5 e §7. Prima: invio sempre alla bobina esterna 255/254. Ora: bobina esterna o slot 1-4. Perché: uso con la BMCU.
- 2026-11-28 18:25 — v1.01: creazione. Prima: nessun manuale. Ora: uso, compilazione, funzionamento, test, limiti. Perché: richiesta di tenere CONTEXT, CHANGELOG, MANUAL aggiornati.
