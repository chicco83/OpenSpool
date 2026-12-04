# OPENSPOOL + TAG BAMBU ORIGINALI — CONTEXT E PIANO (v1.18)
Versione: v1.18 — 2026-12-04 01:01 (Europe/Rome)
Stato: **lettura di un tag Bambu verificata su hardware reale (RC522 + S2 mini, §31)**; lettura tag Bambu e scelta dello slot (bobina esterna o slot 1-4 BMCU) implementate nel firmware e compilate per ESP32-S2 e ESP32-S3 (lolin_s3_mini, esp32-s3-devkitc-1); dal 2026-11-30 anche con lettore RC522 al posto del PN532 (§21), compilato ma non provato; decodifica e derivazione chiavi provate su PC con vettori noti; **non ancora provati: invio MQTT, A1+BMCU, PN532, tag NTAG OpenSpool**.

Il file è completo e autosufficiente: si legge da solo, senza altri file e senza conoscere le conversazioni precedenti.

---

## 1. OBIETTIVO
Far leggere al lettore RFID del progetto OpenSpool (ESP32 + PN532) anche i tag **originali Bambu Lab** (MiFare Classic 1k), in modo che tipo di filamento, colore e temperature arrivino alla stampante senza dover scrivere un tag OpenSpool per ogni bobina.

## 2. SITUAZIONE DELL'UTENTE (fatti dichiarati)
- Stampante: Bambu Lab **A1** con una **BMCU** (clone di AMS Lite, scheda ZWZ). **Non ha un AMS originale.**
- La BMCU non ha un lettore RFID proprio: tipo e colore del filamento oggi si impostano a mano.
- Compra **filamenti Bambu originali**, quindi ha già i tag Bambu su ogni bobina.
- Con la BMCU la **firma RSA dei tag non viene verificata da nessuno**: non serve né copiarla né simularla. Basta leggere i dati in chiaro.
- Non è ancora confermato se l'utente abbia già costruito o comprato il lettore OpenSpool Mini (ESP32 + PN532). Va chiesto come primo punto.

## 3. STATO VERIFICATO DEL PROGETTO OPENSPOOL (ricerca del 2026-11-28)
- Repo principale: `github.com/spuder/OpenSpool` (565 commit, badge firmware `openspool-1.21.2`, 44 issue aperte, 12 pull request, 791 stelle). La pagina non mostra le date degli ultimi commit, quindi l'attività dopo il 2025 **non è confermabile da lì**.
- Tabella protocolli del progetto:
  - OpenSpool (NTAG215/216, record NDEF JSON): lettura sì, scrittura sì.
  - Bambu (MiFare Classic 1k): lettura **"in progress"**, scrittura no.
  - OpenTag (NTAG216): in progress.
- Il lettore, oggi, legge **solo** tag OpenSpool. Il blocco sui tag Bambu è di sviluppo software, non di hardware: il PN532 a 13,56 MHz legge MiFare Classic.
- Il firmware è basato su ESPHome (scheda ESP32-S2 + PN532, striscia LED). I sorgenti della cartella `firmware` non erano leggibili da GitHub (robots.txt): **struttura del firmware ancora da ispezionare**.
- Con le stampanti Bambu con firmware 1.08.05 o successivo, OpenSpool richiede **LAN Mode + Developer Mode** (comunica via MQTT). Su A1 aggiornato è un requisito da attivare, a costo di perdere il cloud Bambu.
- Non confermato: se OpenSpool sappia indirizzare gli slot di una BMCU (potrebbe sincronizzare solo la bobina esterna, oppure gli slot se la BMCU si presenta come AMS Lite). Da testare.
- Progetti collegati trovati:
  - `github.com/m0h31h31/3DPrint-Filament-RFID-Tool`: app Android (9.0+, NFC con MiFare Classic) che legge i tag Bambu (tipo, colore, peso, temperature), esporta blocchi e chiavi, scrive su tag vuoti FUID/CUID. Non scrive su tag Bambu originali. Data ultimo aggiornamento non visibile (202 commit).
  - `github.com/drndos/openspoolman`: funzione simile a OpenSpool solo con telefono, server e SpoolMan. v0.3.0 del 2025-12-23.
  - `github.com/maziggy/spoolbuddy`: NFC + peso bobina per Bambu. Pagina non aperta (errore), formati tag supportati **non verificati**.
  - SimplyPrint scrive tag in formato OpenSpool.
  - Bambu-Research-Group/RFID-Tag-Guide: documentazione di riferimento sui tag Bambu.

## 4. COME SONO FATTI I TAG BAMBU (fonte: Bambu-Research-Group/RFID-Tag-Guide)
Tag MiFare Classic 1k, 16 settori da 4 blocchi da 16 byte. I numeri sono little-endian.

| Dato | Settore | Blocco assoluto | Offset | Lunghezza | Tipo |
|---|---|---|---|---|---|
| Tipo materiale | 0 | 2 | 0 | 16 | testo |
| Tipo dettagliato (es. "PLA Basic") | 1 | 4 | 0 | 16 | testo |
| Colore RGBA | 1 | 5 | 0 | 4 | 4 byte RGBA |
| Peso bobina (g) | 1 | 5 | 4 | 2 | uint16 LE |
| Diametro filamento (mm) | 1 | 5 | 8 | 4 (la fonte dice 8: **non verificato**) | float LE |
| Temperatura asciugatura (°C) | 1 | 6 | 0 | 2 | uint16 LE |
| Tempo asciugatura (h) | 1 | 6 | 2 | 2 | uint16 LE |
| Tipo temperatura piatto | 1 | 6 | 4 | 2 | uint16 LE, significato ignoto |
| Temperatura piatto (°C) | 1 | 6 | 6 | 2 | uint16 LE |
| Temperatura hotend massima (°C) | 1 | 6 | 8 | 2 | uint16 LE |
| Temperatura hotend minima (°C) | 1 | 6 | 10 | 2 | uint16 LE |
| Tray UID | 2 | 9 | 0 | 16 | testo |
| Data/ora produzione | 3 | 12 | 0 | 16 | ASCII `anno_mese_giorno_ora_minuto` |

Altri fatti:
- Il blocco 3 di ogni settore (blocchi 3, 7, 11 … 63) è il trailer con le chiavi: Key A byte 0-5, access bits byte 6-9, Key B byte 10-15.
- Tutti i tag Bambu usano access bits `87 87 87 69` e Key B sempre a zero.
- Settori 4-9 quasi vuoti; settori 10-15 contengono la firma RSA-2048 (non serve leggerli).
- **Per il nostro scopo bastano i settori 0 e 1** (blocchi 2, 4, 5, 6), più l'UID.

## 5. DERIVAZIONE DELLE CHIAVI (fonte: `deriveKeys.py` del RFID-Tag-Guide)
- Algoritmo: **HKDF con SHA-256** (libreria Cryptodome).
- Input (IKM): l'**UID** del tag.
- Salt (hex): `9a759cf2c4f7caff222cb9769b41bc96` (nello script la variabile si chiama `master`, ma è passata come salt).
- Info/context: `b"RFID-A\0"` (cioè `52 46 49 44 2D 41 00`).
- Output: **96 byte = 16 chiavi A da 6 byte**, consecutive. La chiave i-esima si usa per il settore i-esimo (**ipotesi: ordine sequenziale, non ancora verificata sul codice del tool né su un tag reale**).
- Chiamata originale: `HKDF(uid, 6, master, SHA256, 16, context=b"RFID-A\0")`.

## 6. PIANO (un passo alla volta)
1. **Verificare l'hardware**: l'utente ha già il lettore OpenSpool Mini (ESP32 + PN532)? Quale scheda esatta?
2. **Test di lettura isolato** (prima di toccare OpenSpool): sketch minimo ESP32 + PN532 che legge l'UID di un tag Bambu, calcola le chiavi, autentica i settori 0 e 1 e stampa su seriale tipo, colore, temperature. Obiettivo: confermare la mappatura chiave→settore.
3. **Ispezionare il firmware OpenSpool** (`firmware/openspool-mini.yaml` e componenti): capire dove avviene la lettura NFC e dove si costruisce il messaggio MQTT.
4. **Innestare la lettura Bambu** nel firmware (componente personalizzato in C++ per ESPHome o fork): tradurre i campi del tag nel formato che OpenSpool già invia alla stampante.
5. **Test sulla A1 + BMCU**: verificare se tipo e colore arrivano agli slot oppure solo alla bobina esterna. Attivare LAN Mode e Developer Mode.
6. Se funziona: valutare una pull request al progetto OpenSpool (il supporto Bambu risulta "in progress").
7. Creare nel progetto i documenti richiesti dalle preferenze di lavoro: CLAUDE.md, CONTEXT, CHANGELOG, MANUAL.

## 7. DECISIONI PRESE
- 2026-11-28: l'utente ha deciso di **sviluppare il supporto ai tag Bambu in proprio** invece di aspettare il progetto. Motivo: compra solo bobine Bambu originali e vuole evitare di scrivere un tag OpenSpool per ogni bobina.
- 2026-11-28: **non si copia né si simula la firma RSA**, perché la BMCU non la controlla.

## 8. ALTERNATIVA IMMEDIATA (se lo sviluppo si blocca)
Per ogni bobina Bambu: leggere una volta il tag originale con l'app m0h31h31 (o con lo script del punto 9), poi scrivere un adesivo NTAG215 in formato OpenSpool con gli stessi dati e incollarlo sulla bobina. Funziona subito, ma è un lavoro manuale per bobina.

## 9. CODICE — derivazione chiavi in Python (strumento di verifica)
Versione 1.00 — 2026-11-28. Solo standard library. Serve a calcolare le 16 chiavi di un UID e a confrontarle con quelle lette da un'app o da un Proxmark. Verificato il 2026-11-28: su un UID di prova (`04A1B2C3`) le 16 chiavi coincidono con quelle prodotte dalla libreria Cryptodome `HKDF(uid, 6, salt, SHA256, 16, context=b"RFID-A\0")` (prima chiave `2235AEC2322C`, seconda `BF605B2807A0`). **Non provato su un tag reale.**

```python
# derive_bambu_keys.py — v1.00 — 2026-11-28
# Deriva le 16 chiavi A (6 byte ciascuna) di un tag Bambu Lab dal suo UID.
# Algoritmo: HKDF-SHA256, come in deriveKeys.py del Bambu-Research-Group.
import hmac
import hashlib
import sys

# Salt fisso (nello script originale la variabile si chiama "master")
SALT = bytes.fromhex("9a759cf2c4f7caff222cb9769b41bc96")
# Info string: "RFID-A" seguito da un byte nullo
INFO = b"RFID-A\x00"


def hkdf_sha256(ikm: bytes, salt: bytes, info: bytes, length: int) -> bytes:
    # Fase "extract": PRK = HMAC(salt, ikm)
    prk = hmac.new(salt, ikm, hashlib.sha256).digest()
    # Fase "expand": T(i) = HMAC(PRK, T(i-1) + info + contatore)
    okm = b""
    t = b""
    i = 1
    while len(okm) < length:
        t = hmac.new(prk, t + info + bytes([i]), hashlib.sha256).digest()
        okm += t
        i += 1
    return okm[:length]


def derive_keys(uid: bytes) -> list:
    # 96 byte totali = 16 chiavi da 6 byte, in ordine di settore (ipotesi)
    okm = hkdf_sha256(uid, SALT, INFO, 96)
    return [okm[i * 6:(i + 1) * 6] for i in range(16)]


if __name__ == "__main__":
    # Uso: python derive_bambu_keys.py 04A1B2C3  (UID in esadecimale)
    uid = bytes.fromhex(sys.argv[1])
    for n, key in enumerate(derive_keys(uid)):
        print(f"settore {n:2d}: {key.hex().upper()}")
```

Per ESP32 la stessa logica (HKDF-SHA256) è disponibile in mbedTLS (`mbedtls_hkdf`), già inclusa nel framework ESP-IDF.

## 10. PUNTI APERTI
1. Esiste già il lettore OpenSpool Mini costruito? Quale scheda?
2. Mappatura chiave→settore da confermare su un tag reale.
3. Lunghezza del campo "diametro" (4 o 8 byte) da verificare.
4. Struttura del firmware OpenSpool da ispezionare (sorgenti non leggibili da GitHub via web; clonare il repo in locale).
5. Comportamento di OpenSpool con gli slot della BMCU: da testare.
6. Data dell'ultima attività reale del repo spuder/OpenSpool (guardare la pagina dei commit dal browser).

## 11. TRAPPOLE NOTE
- Con firmware Bambu 1.08.05+ senza LAN Mode + Developer Mode OpenSpool non comunica con la stampante.
- Le app Android leggono i tag Bambu solo se il telefono supporta MiFare Classic: alcuni telefoni rilevano il tag ma non lo leggono.
- I tag Bambu originali non si possono riscrivere/clonare in modo valido per un AMS originale; ma la BMCU non controlla la firma.

## 12. FONTI
- https://github.com/spuder/OpenSpool
- https://github.com/RobThree/OpenSpool (fork)
- https://github.com/Bambu-Research-Group/RFID-Tag-Guide (file BambuLabRfid.md e deriveKeys.py)
- https://github.com/m0h31h31/3DPrint-Filament-RFID-Tool
- https://github.com/drndos/openspoolman
- https://github.com/maziggy/spoolbuddy
- https://devices.esphome.io/devices/OpenSpool
- https://www.tindie.com/products/spuder/openspool-mini/
- https://help.simplyprint.io/en/article/openspool-nfc-standard-in-simplyprint-14b7ljb/

---

## 13. LAVORO SVOLTO NELLA SESSIONE DI CODICE (2026-11-28) — NOVITÀ v1.01
Fatti verificati leggendo il codice (non il racconto di sessioni precedenti):
- **Repo `chicco83/OpenSpool`** = fork di spuder/OpenSpool, ultimo commit originale `c060a06`. Firmware ESPHome in `firmware/`: `common.yaml` + `conf.d/*.yaml` + componenti locali `components/pn532` e `components/nfc` (copia modificata dei componenti ESPHome). Schede: `lolin_s2_mini.yaml` (ESP32-S2), `lolin_s3_mini.yaml`, `esp32-s3-devkitc-1.yaml`.
- Punto di lettura NFC: `conf.d/pn532_rfid-solo.yaml`, trigger `on_tag`: cerca un record NDEF `application/json` con `"protocol":"openspool"`, accende LED verde/rosso e pubblica via MQTT `device/<seriale>/request` il payload `ams_filament_setting` costruito da `bambulabs::generate_mqtt_payload(json, 255, 254)` in `firmware/bambu.h`. **ams_id 255 / tray_id 254 = bobina ESTERNA**: oggi il firmware non indirizza gli slot di un AMS/BMCU (punto aperto n. 5 invariato).
- Il codice era già predisposto: `common.yaml` aveva `CONFIG_MBEDTLS_HKDF_C: y` ("Needed for bambu KDF") e un blocco `external_components` commentato con `#TODO: uncomment when ready for bambu support`.
- **Codice di riferimento m0h31h31/3DPrint-Filament-RFID-Tool** (clone `675832e`, 2026-10-29), file `NfcTagReader.kt` e `NfcTagProcessor.kt`. Conferme: (a) salt HKDF identico a quello del RFID-Tag-Guide (`9a759cf2c4f7caff222cb9769b41bc96`); (b) info `"RFID-A\0"`; (c) **mappatura chiave→settore sequenziale confermata** (chiave i-esima = byte [6i, 6i+6) dell'output, per il settore i) — ora supportata da due fonti indipendenti, ma ancora non provata su un tag reale con il nostro PN532; (d) **diametro: float32 LE se i byte 12-15 del blocco 5 sono zero, altrimenti float64 LE** (chiude il punto aperto n. 3); (e) **blocco 1 = 8 byte material variant id (es. `A00-K0`) + 8 byte material ID (es. `GFA00`)**: il material ID è esattamente il `tray_info_idx` che la stampante vuole, quindi non serve più indovinarlo dalla tabella tipo/marca; (f) l'app deriva anche le chiavi B (info `"RFID-B\0"`) — questo contraddice l'appunto "Key B sempre a zero" del §4: per la sola lettura usiamo solo le chiavi A e il punto non influisce.
- **Strumenti**: ESPHome **2025.8.1** (stessa versione della CI, `.github/workflows/esphome.yaml`) installato in un virtualenv Python 3.12 (`/tmp/claude-0/esp`, non nel repo; con Python 3.13 `pip install esphome` fallisce su `crcmod`). Compilazione di base di `lolin_s2_mini.yaml` OK (165 s la prima volta, flash 66,5 %, RAM 11,4 %).

Cosa è stato implementato (file modificati/creati, tutti in `firmware/`):
1. `components/pn532/bambu_tag.h` (NUOVO, v1.00): derivazione delle 16 chiavi A con `mbedtls_hkdf` (SHA-256), decodifica dei blocchi 1, 2, 4, 5, 6 in una struttura `BambuTag`, validazione di sanità (tipo non vuoto; hotend max tra 100 e 400 °C, hotend min tra 100 e max), conversione in JSON OpenSpool: `{"version":"1.0","protocol":"openspool","color_hex":"RRGGBBAA","type":"PLA","min_temp":190,"max_temp":230,"brand":"Bambu","tray_info_idx":"GFA00","sub_brand":"PLA Basic","source":"bambu_rfid"}`. Solo logica pura: si prova anche su PC.
2. `components/pn532/pn532_mifare_classic.cpp` + `pn532.h`: nuova `PN532::read_bambu_tag_()`: autentica il settore 0 con la chiave A[0] (blocco 0), legge i blocchi 1 e 2, autentica il settore 1 con la chiave A[1] (blocco 4), legge i blocchi 4, 5, 6; poi costruisce un tag con un record NDEF `application/json` contenente il JSON sopra. `read_mifare_classic_tag_()` la prova per prima; se non è un tag Bambu (autenticazione fallita) prosegue col vecchio percorso NDEF (lasciato invariato). **Idea chiave**: poiché il tag Bambu viene "travestito" da tag OpenSpool, tutto il resto (`on_tag` in `pn532_rfid-solo.yaml`, LED, MQTT) funziona senza modifiche.
3. `bambu.h`: `generate_mqtt_payload` ora usa `tray_info_idx` dal JSON se presente (altrimenti la tabella come prima; la riga precedente è lasciata come commento datato) e aggiunge `tray_sub_brands` se il JSON ha `sub_brand`.
4. `common.yaml`: abilitato `external_components` (source local, path `components`, components `[pn532, nfc]`) a livello principale (il blocco commentato originale era annidato sotto `esp32:` e quindi non avrebbe funzionato).
5. `test/bambu_tag_test.cpp`, `test/mbedtls_host_config.h`, `test/run_host_test.sh` (NUOVI): test su PC.

Risultati misurati:
- Compilazione `lolin_s2_mini.yaml` con le modifiche: OK in 32 s; flash 66,7 % (1.224.157 byte contro 1.220.897 di prima: **+3.260 byte**); RAM 11,4 % invariata; la stringa `Bambu tag:` è presente nel binario (componenti locali davvero usati). Il box "Error: No such option: --ng" nel log è un warning di `esp-idf-size` presente anche nella build di base, non riguarda il codice.
- Test su PC (`sh firmware/test/run_host_test.sh`, mbedTLS dell'ESP-IDF): **TUTTI OK**. Verifica: per UID `04A1B2C3` chiave settore 0 = `2235AEC2322C` e settore 1 = `BF605B2807A0` (coincidono con Cryptodome HKDF); parsing di blocchi sintetici (PLA Basic, colore FF6A13FF, 1000 g, 1,75 mm, hotend 190-230, piatto 55); diametro float32 e float64; blocchi a zero rifiutati.
- Il test usa blocchi **sintetici scritti da noi seguendo il layout**: dimostra la coerenza interna del codice, **non** che un tag Bambu vero abbia quel contenuto.

## 14. DECISIONI PRESE IN QUESTA SESSIONE
- 2026-11-28: integrare la lettura Bambu **dentro i componenti locali pn532** (non come lambda YAML) perché richiede autenticazioni MiFare con chiavi calcolate, impossibili da esprimere nel YAML. Perché: l'API di autenticazione è privata in `PN532`.
- 2026-11-28: **tradurre il tag Bambu in un NDEF JSON OpenSpool sintetico** invece di modificare `pn532_rfid-solo.yaml`. Perché: zero modifiche alla logica già collaudata a valle, e lo stesso JSON compare in "NFC Raw Data" nella web UI, utile per il debug.
- 2026-11-28: usare `tray_info_idx` letto dal tag (blocco 1) e non la tabella di mappatura. Perché: è il valore autentico scelto da Bambu.
- 2026-11-28: nessun codice di scrittura verso tag Bambu; la firma RSA non viene letta né simulata (invariato).

## 15. PUNTI APERTI AGGIORNATI (v1.01)
1. **Hardware**: l'utente ha già il lettore (ESP32 + PN532)? Quale scheda? (invariato, bloccante per la prova reale).
2. **Prova su tag reale**: flashare, passare una bobina Bambu e controllare nel log `Bambu tag: ...` e in "NFC Raw Data". Se l'autenticazione del settore 0 fallisce: verificare ordine dei byte dell'UID (4 byte), collegamento SPI/I2C del PN532 e se l'app m0h31h31 sul telefono legge lo stesso tag.
3. Comportamento con gli **slot della BMCU**: il firmware invia ams_id 255 / tray_id 254 (bobina esterna). Per la BMCU servono ams_id 0 e tray_id 0-3 (da verificare sulla stampante) e un modo per scegliere lo slot (es. 4 lettori come `openspool-ams.yaml`, oppure un selettore). Non fatto.
4. Con firmware A1 recente servono **LAN Mode + Developer Mode** (invariato).
5. Il firmware ricompilato per ESP32-S3 (`lolin_s3_mini.yaml`, `esp32-s3-devkitc-1.yaml`) e per `openspool-ams.yaml` non è stato compilato in questa sessione (solo `lolin_s2_mini.yaml`); `pn532_rfid-ams.yaml` (multi-lettore) non è stato modificato né provato.
6. Valutare una pull request verso spuder/OpenSpool (non creata: serve richiesta esplicita).
7. Data dell'ultima attività reale del repo spuder/OpenSpool (invariato).
8. Eventuale lettura di colori multipli (blocco 16 nell'app m0h31h31, marker 0x0002) e della data di produzione: non implementate, non servono alla BMCU.

## 16. TRAPPOLE NOTE AGGIUNTIVE (v1.01)
- Con Python 3.13 `pip install esphome` fallisce (crcmod): usare Python 3.12 (`uv venv -p 3.12`).
- Dopo un'autenticazione fallita un tag MiFare va riselezionato: per questo `read_bambu_tag_` è provata per prima ma, se fallisce, il vecchio percorso NDEF su MiFare Classic può fallire a sua volta nella stessa scansione (irrilevante per OpenSpool, che usa NTAG; si riprova alla scansione dopo).
- `lolin_s2_mini.yaml` fissa `wifi.output_power: 10` per evitare reset durante le operazioni PN532.
- Il test su PC dipende dalle sorgenti mbedTLS scaricate da PlatformIO dopo la prima compilazione ESPHome.

## 17. SCELTA DELLO SLOT PER LA BMCU — NOVITÀ v1.02 (2026-11-28)
Richiesta dell'utente: "imposta la scelta dello slot per la BMCU". Implementato (firmware, solo `lolin_s2_mini.yaml` compilata):
- `conf.d/bambu_printer.yaml`: nuovo select **"Target Slot"** (id `bambu_target_slot`), opzioni `External spool`, `Slot 1`, `Slot 2`, `Slot 3`, `Slot 4`; valore iniziale `External spool`; `restore_value: true` (resta dopo il riavvio); compare nella web UI nel gruppo "Printer settings".
- `firmware/bambu.h`: nuova funzione `bambulabs::slot_to_ids(slot, ams_id, tray_id)`: `External spool` → ams_id 255 / tray_id 254 (come prima); `Slot N` (N da 1 a 4) → ams_id 0 / tray_id N-1; qualunque altro testo → 255/254 (sicuro: bobina esterna).
- `conf.d/pn532_rfid-solo.yaml`: la pubblicazione MQTT dopo la lettura del tag usa `slot_to_ids(id(bambu_target_slot).state, ...)`; la riga precedente (`generate_mqtt_payload(..., 255, 254)`) è lasciata come commento datato.
- `conf.d/automation.yaml`: anche il pulsante manuale che invia il filamento impostato nella web UI usa lo slot scelto (prima 255/254 fisso).
- Perché 0 / 0-3: sono i valori che `conf.d/pn532_rfid-ams.yaml` già usava per i suoi lettori (ams_id 0, tray_id 0 e 1) e quelli di un AMS Lite sulla A1. **Non verificato sulla BMCU reale**: la BMCU potrebbe presentarsi con un ams_id diverso; se la stampante non aggiorna lo slot, guardare il messaggio MQTT `report` della stampante per l'ams_id reale.
- Uso: caricare la bobina nello slot N della BMCU, selezionare "Slot N" nella web UI, avvicinare il tag Bambu → il lettore invia tipo/colore/temperature a quello slot.
- Un solo lettore: lo slot si sceglie a mano prima di ogni lettura (nessuna rilevazione automatica di quale slot ha la bobina). `pn532_rfid-ams.yaml` (più lettori con slot fissi) non è stato toccato.
Misure: build `lolin_s2_mini.yaml` OK, flash 1.224.625 byte (66,7 %; +468 byte rispetto a v1.01 con 1.224.157), RAM 11,4 %; la stringa "Target Slot" è nel binario. Test su PC della sola funzione `slot_to_ids` (estratta da bambu.h, prova non salvata nel repo): External spool→255/254, Slot 1→0/0, Slot 2→0/1, Slot 3→0/2, Slot 4→0/3, "Slot 5", "" e "Slot 0"→255/254: tutti corretti.
Errore incontrato e corretto: `current_option()` non esiste sul select di ESPHome 2025.8.1 → si usa `.state`.

## 18. PUNTI APERTI AGGIORNATI (v1.02)
1. Hardware: l'utente ha il lettore ESP32 + PN532? Quale scheda? (bloccante per ogni prova reale).
2. Prova su tag reale (log `Bambu tag: ...`, campo "NFC Raw Data").
3. **Prova della scelta slot sulla A1+BMCU**: verificare che ams_id 0 / tray_id 0-3 aggiorni davvero lo slot (la BMCU potrebbe usare un altro ams_id).
4. LAN Mode + Developer Mode sulla A1.
5. Compilare le altre schede (S3) e `openspool-ams.yaml`.
6. Eventuale pull request verso spuder/OpenSpool (solo su richiesta).
7. Opzionale: salvare nel repo un test per `slot_to_ids` (oggi provata solo con prova ad hoc).
(Sostituisce il §15 per i punti 3 e 5 del §15, che riguardavano gli slot: ora implementati ma non provati sull'hardware.)

## 19. COMPILAZIONE ESP32-S3 — NOVITÀ v1.03 (2026-11-28)
Richiesta: "Compila anche la versione per ESP32-S3". Compilate con ESPHome 2025.8.1, stato del ramo `ccr-45e183f0-11ftg7` dopo il commit `a63d0c5`:
| Scheda | File | Esito | Flash | RAM | Tempo |
|---|---|---|---|---|---|
| ESP32-S2 (Lolin S2 mini) | `lolin_s2_mini.yaml` | OK (§17) | 1.224.625 B (66,7 %) | 37.232 B (11,4 %) | 32 s |
| ESP32-S3 (Lolin S3 mini, 1 lettore) | `lolin_s3_mini.yaml` | OK | 1.254.138 B (68,3 %) | 39.916 B (12,2 %) | 97 s |
| ESP32-S3 DevKitC-1 (4 lettori, `openspool-ams.yaml`) | `esp32-s3-devkitc-1.yaml` | OK | 1.268.918 B (69,2 %) | 40.324 B (12,3 %) | 97 s |
Nessun errore di compilazione (il box "No such option: --ng" di esp-idf-size è il warning noto, non riguarda il codice). `esphome config` valido per entrambe.
Cose da sapere:
- `lolin_s3_mini.yaml` include `openspool-mini.yaml` → stesso percorso del lettore singolo: lettura Bambu + select "Target Slot" funzionano come sul S2.
- `esp32-s3-devkitc-1.yaml` usa `openspool-ams.yaml` / `conf.d/pn532_rfid-ams.yaml` (4 lettori con slot fissi 0/0, 0/1, …): usa gli stessi componenti pn532/nfc locali, quindi anche lì i tag Bambu sono letti, ma `pn532_rfid-ams.yaml` **non è stato modificato né provato** e non usa il select "Target Slot" (ogni lettore ha il suo slot).
- Compilare ≠ funzionare: nessuna delle due build è stata provata su scheda. I pin `lolin_s3_mini.yaml` hanno note `#TODO` degli autori su possibili conflitti con la PSRAM (GPIO34, GPIO36).
- Restano fuori: `lolin_s2_mini.yaml` sul S2 già coperto; nessun'altra scheda esiste nel repo.

## 20. PUNTI APERTI AGGIORNATI (v1.03)
1. Hardware: l'utente ha il lettore? Quale scheda esatta (S2 mini, S3 mini o DevKitC)? Bloccante per le prove reali.
2. Prova su tag Bambu reale (log `Bambu tag: ...`).
3. Prova dello slot sulla A1+BMCU (ams_id 0 / tray_id 0-3 da confermare).
4. LAN Mode + Developer Mode sulla A1.
5. Verificare i pin della scheda scelta (note TODO PSRAM su `lolin_s3_mini.yaml`).
6. Eventuale pull request verso spuder/OpenSpool (solo su richiesta).
7. Opzionale: test salvato nel repo per `slot_to_ids`.
(Sostituisce il §18: il punto 5 del §18 "compilare le altre schede" è chiuso.)

## 21. LETTORE RC522 AL POSTO DEL PN532 — NOVITÀ v1.04 (2026-11-30)
Richiesta: "adatta il codice per usare un rc522". Il RC522 (chip NXP MFRC522, 13,56 MHz) NON è compatibile con il componente `pn532` di ESPHome (protocollo e registri diversi), e il componente `rc522` di ESPHome legge solo l'UID (niente autenticazione MiFare né lettura blocchi): serviva un driver nuovo.
Fatto (tutto in `firmware/`):
- `components/rc522_nfc/` (NUOVO, v1.00: `__init__.py`, `rc522_nfc.h`, `rc522_nfc.cpp`): driver MFRC522 via SPI scritto da zero. Funzioni: reset e inizializzazione (timer 25 ms, ASK 100 %, CRC 0x6363, guadagno 48 dB, antenna on); WUPA/REQA; anticollisione e selezione a cascata (UID 4, 7 o 10 byte); CRC_A con il coprocessore del chip; autenticazione MiFare (comando MFAuthent con chiave A, il Crypto1 lo fa l'hardware); lettura blocchi (READ 0x30 con verifica CRC); HLTA. Lettura tag: MiFare Classic (SAK 0x08/0x18/0x09) → stessa decodifica Bambu del PN532 (settori 0 e 1, blocchi 1, 2, 4, 5, 6) con NDEF JSON OpenSpool sintetico; NTAG/Ultralight (SAK 0x00) → legge il CC (pagina 3), cerca il TLV NDEF 0x03 e restituisce il messaggio (tag OpenSpool NTAG215/216). Produce `nfc::NfcTag` e usa `nfc::NfcOnTagTrigger`: `on_tag` e `on_tag_removed` hanno la stessa firma del pn532, quindi `conf.d` cambia pochissimo. Presenza tag: dopo ogni contatto il tag è messo in HALT e a ogni update() si riesegue WUPA+selezione; stesso UID = nessun evento; 2 mancate risposte di fila = `on_tag_removed`.
- `components/nfc/bambu_tag.h` (v1.01): spostato da `components/pn532/` e namespace cambiato da `esphome::pn532::bambu` a `esphome::nfc::bambu`, per condividerlo tra PN532 e RC522 (il test su PC e `pn532_mifare_classic.cpp` aggiornati di conseguenza).
- `conf.d/rc522_rfid-solo.yaml` (NUOVO): derivato da `pn532_rfid-solo.yaml` (stessa logica on_tag, LED, MQTT con select "Target Slot"); blocco `rc522_nfc:` al posto di `pn532_spi:`; `spi_data_rate: 1MHz`, `update_interval: 500ms`; senza il pulsante "Write NFC" (il RC522 qui non scrive).
- Split di `common.yaml`: il contenuto comune è ora in `common_base.yaml` (v1.00); `common.yaml` (v1.01) = base + `conf.d/pn532_rfid-solo.yaml` (comportamento di prima); nuovo `common_rc522.yaml` = base + `conf.d/rc522_rfid-solo.yaml`; nuovo `openspool-mini-rc522.yaml`. In `common_base.yaml` `external_components` ora elenca `[pn532, nfc, rc522_nfc]`.
- Schede: NUOVI `lolin_s2_mini_rc522.yaml` e `lolin_s3_mini_rc522.yaml` (stessi pin SPI delle versioni PN532; `extra.yaml` non incluso perché scrive tag con il PN532). Non esiste una variante RC522 della DevKitC a 4 lettori.
Cablaggio RC522 (alimentare a 3,3 V, mai 5 V): SDA(SS) → `rfid0_ss_pin`; SCK → `spi2_clk_pin`; MOSI → `spi2_mosi_pin`; MISO → `spi2_miso_pin`; 3.3V → 3V3; GND → GND; RST → 3V3 (oppure a un GPIO e aggiungere `reset_pin:` in `rc522_rfid-solo.yaml`); IRQ non usato. Pin: S2 mini SDA GPIO34, SCK GPIO36, MOSI GPIO35, MISO GPIO37; S3 mini SDA GPIO34, SCK GPIO38, MOSI GPIO36, MISO GPIO44.
Misure (ESPHome 2025.8.1): `lolin_s2_mini_rc522.yaml` OK, flash 1.213.081 B (66,1 %), RAM 37.168 B (11,3 %); `lolin_s3_mini_rc522.yaml` OK, flash 1.239.982 B (67,6 %), RAM 39.684 B (12,1 %). Regressione PN532 dopo lo spostamento di `bambu_tag.h` e lo split di `common.yaml`: `lolin_s2_mini.yaml` OK 1.224.629 B (prima 1.224.625), `lolin_s3_mini.yaml` OK 1.254.134 B (prima 1.254.138), `esp32-s3-devkitc-1.yaml` OK 1.269.074 B (prima 1.268.918): tutte compilano, nessun errore. Test su PC di `bambu_tag.h`: TUTTI OK. La stringa "RC522 trovato" è nel binario RC522.
NON provato: nessun RC522 reale, nessun tag. Il driver è stato scritto seguendo il datasheet MFRC522 e il comportamento della libreria Arduino MFRC522 a memoria, senza poterli consultare né simulare il chip in questa sessione: è il punto più a rischio. Se compare `RC522 non risponde (VersionReg=0x..)` nei log: controllare cablaggio e alimentazione (VersionReg valido: 0x91, 0x92, o 0x88 per i cloni FM17522). Se il chip risponde ma il tag non si legge: provare un altro `data_rate`, avvicinare il tag (il campo del RC522 è corto, circa 3 cm), provare lo stesso tag con l'app m0h31h31.
Limiti: sola lettura (nessuna scrittura NDEF); un solo tag nel campo (con più tag la collisione fa fallire la lettura); `update_interval` di 500 ms come compromesso tra reattività e carico.
Decisioni: (1) driver nuovo invece di patchare il componente `rc522` di ESPHome, perché quello non ha autenticazione né lettura blocchi; (2) stessa firma `on_tag` del pn532 per riusare tutta la logica a valle; (3) RST senza pin hardware di default (reset software) per ridurre i fili; (4) niente scrittura tag nella variante RC522, perché non necessaria alla BMCU (i tag Bambu esistono già).
Incidente di sessione (nessun danno): uno script di documentazione lanciato con heredoc non quotato ha fatto interpretare alla shell i backtick del testo come comandi; sono falliti o innocui (nessun file modificato, verificato con git status) e lo script Python non ha scritto nulla; rifatto con lo script in un file.

## 22. PUNTI APERTI AGGIORNATI (v1.04)
1. Hardware: quale scheda e quale lettore ha davvero l'utente (il RC522 sembra di sì)? Cablaggio fatto? Serve per le prove reali.
2. Prima prova del RC522: log all'avvio (`RC522 trovato, VersionReg=0x..`), poi una bobina Bambu (`Bambu tag: ...`) e un tag NTAG OpenSpool.
3. Prova dello slot sulla A1+BMCU (ams_id 0 / tray_id 0-3 da confermare).
4. LAN Mode + Developer Mode sulla A1.
5. Pin della scheda scelta (note TODO PSRAM su `lolin_s3_mini*.yaml`).
6. Eventuale scrittura di tag NDEF col RC522 (non implementata), eventuale variante RC522 a più lettori (non esiste).
7. Eventuale pull request verso spuder/OpenSpool (solo su richiesta).
8. Opzionale: test salvato nel repo per `slot_to_ids`.
(Sostituisce il §20.)

## 23. LAVORO SU `main` — NOVITÀ v1.05 (2026-12-03)
Richiesta dell'utente: "porta il lavoro su main e usa solo quello". Motivo: l'utente ha clonato il repo (cartella Google Drive `G:\Il mio Drive\CRISTIANO\VIBE CODING\openspool`) e ha trovato solo `main`, senza manuale.
Fatto e verificato: `origin/main` era a `c060a06` (ultimo commit del progetto originale), antenato del ramo `ccr-45e183f0-11ftg7`; eseguito fast-forward di `main` al commit `4cf0f72` e `git push origin main` riuscito; `git rev-parse` conferma che `main`, `origin/main` e il ramo coincidono (`4cf0f7266ea34e9248e8076a488473b5032b2065`). Nessuna pull request, nessun merge commit.
Regola da ora: tutto il lavoro si fa e si pubblica su `main` (commit per nome file, `git pull --rebase`, push su `main`). Il ramo `ccr-45e183f0-11ftg7` resta sul remoto come copia ferma al commit `4cf0f72` e non si usa più. Per l'utente: nella cartella clonata basta `git pull` su `main` per avere MANUAL.md, CHANGELOG.md, CLAUDE.md, questo CONTEXT e `firmware/`.
Trappola: il repo è su Google Drive: la sincronizzazione può rallentare/corrompere `.git` e le build ESPHome (`firmware/.esphome` è molto grande); compilare da una copia fuori da Drive (per esempio `C:\openspool`).

## 24. PUNTI APERTI AGGIORNATI (v1.05)
1. Cablare il RC522 sull'S2 mini (scheda consigliata: il D1 mini classico ESP8266 non è supportato), compilare `lolin_s2_mini_rc522.yaml`, caricare e inviare il log di avvio (`RC522 trovato, VersionReg=0x..`).
2. Prova con bobina Bambu (`Bambu tag: ...`) e con tag NTAG OpenSpool.
3. Prova dello slot sulla A1+BMCU (ams_id 0 / tray_id 0-3 da confermare).
4. LAN Mode + Developer Mode sulla A1.
5. Eventuale pull request verso spuder/OpenSpool (solo su richiesta).
6. Opzionale: test salvato nel repo per `slot_to_ids`; scrittura NDEF con RC522 (non implementata).
(Sostituisce il §22.)

## 25. SCHEMA DI CABLAGGIO VISUALE — NOVITÀ v1.06 (2026-12-03)
Richiesta: "creami uno schema di cablaggio visuale stile Fritzing". Creato lo schema RC522 + ESP32-S2 mini in vista breadboard semplificata (non è un file Fritzing .fzz: è un disegno SVG + PNG, per non dipendere dal programma):
- `docs/cablaggio_rc522_s2mini_v1_00_20261203_2007.svg` (vettoriale, versione 1.00 scritta nel file) e `docs/cablaggio_rc522_s2mini_v1_00_20261203_2007.png` (immagine, 2240x1520 px).
- Contenuto: scheda S2 mini con USB-C, modulo RC522 con antenna, fili colorati con etichette, tabella dei collegamenti, avviso 3,3 V, LED NeoPixel opzionale. Collegamenti disegnati (coincidono con `firmware/lolin_s2_mini_rc522.yaml`): RC522 SDA(SS) ↔ GPIO34 (viola), SCK ↔ GPIO36 (arancio), MOSI ↔ GPIO35 (blu), MISO ↔ GPIO37 (verde), GND ↔ GND (nero), 3.3V ↔ 3V3 (rosso), RST ↔ 3V3 (rosso scuro), IRQ non collegato; LED opzionale: 5V ↔ 5V, GND ↔ GND, DIN ↔ GPIO16.
- Limite dichiarato nel disegno: i pin usati sono raggruppati; sulla scheda S2 mini sono sparsi, quindi si cercano per etichetta (serigrafia con il numero GPIO). L'ordine fisico esatto dei pin dell'S2 mini non è riprodotto (non verificato).
- Verifica: il disegno è stato reso con Chromium (Playwright) e controllato a vista; al primo tentativo c'erano sovrapposizioni di testo (etichette dei pin sul chip, testi del LED coperti dai fili) e sono state corrette prima della consegna.
- Non provato: il cablaggio sul hardware reale.

## 26. PUNTI APERTI AGGIORNATI (v1.06)
1. Cablare il RC522 sull'S2 mini seguendo lo schema, compilare `lolin_s2_mini_rc522.yaml`, caricare e inviare il log di avvio (`RC522 trovato, VersionReg=0x..`).
2. Prova con bobina Bambu (`Bambu tag: ...`) e con tag NTAG OpenSpool.
3. Prova dello slot sulla A1+BMCU (ams_id 0 / tray_id 0-3 da confermare).
4. LAN Mode + Developer Mode sulla A1.
5. Eventuale pull request verso spuder/OpenSpool (solo su richiesta).
6. Opzionale: schema anche per S3 mini / PN532; file Fritzing .fzz vero; test salvato nel repo per `slot_to_ids`; scrittura NDEF con RC522 (non implementata).
(Sostituisce il §24.)

## 27. PRIMO AVVIO SU HARDWARE E PROBLEMA WI-FI — NOVITÀ v1.07 (2026-12-03)
Fatti dichiarati dall'utente / dal log inviato:
- L'utente ha flashato `firmware.factory.bin` (RC522, S2 mini, `main` al commit `a9307c2`) e vede la rete Wi-Fi "OpenSpool" (punto di accesso di configurazione, IP 192.168.4.1, `captive_portal` attivo).
- Dopo aver inserito le credenziali del suo router la rete OpenSpool non è sparita e non riusciva più a collegarsi.
- Log di avvio inviato (22:10): la scheda vede la rete `Xiaomi_1C92` con segnale pieno, tenta la connessione e fallisce ripetutamente con `Disconnected ... reason='Association Expired'` / `Connecting to network failed`. Non compaiono righe del RC522 (`RC522 trovato`) nelle righe ricevute: il log inviato era parziale, il driver non è stato ancora verificato.
Diagnosi (ipotesi, NON verificata): `Association Expired` = il router non risponde alla richiesta di associazione (non è password errata, che darebbe un errore di autenticazione). `lolin_s2_mini_rc522.yaml` copiava dal PN532 `wifi: output_power: 10` (10 dBm, pensato per evitare riavvii in scrittura PN532): con potenza bassa la scheda sente bene il router ma il router può non sentire lei.
Correzione fatta: `lolin_s2_mini_rc522.yaml` v1.01: `wifi: output_power: 17` (la riga precedente `output_power: 10` è lasciata come commento datato). Compilato: OK, flash 1.213.085 B (66,1 %), RAM invariata; nel codice generato compare `set_output_power(17.0f)`. Il file PN532 `lolin_s2_mini.yaml` NON è stato toccato (resta 10). Rischio noto: possibili riavvii per brownout con potenza alta su alcune S2 mini; in tal caso tornare a 10 o, meglio, alimentare da una porta/alimentatore robusto.
Se 17 dBm non basta (da provare lato router, senza reflash): impostare il Wi-Fi 2,4 GHz in WPA2-PSK (AES) solo, canale fisso 1-11, larghezza 20 MHz, disattivare Wi-Fi 6 (802.11ax) sul 2,4 GHz e WPA3/PMF obbligatorio, controllare filtri MAC e numero massimo di client; tenere la scheda vicina al router. Altra opzione non implementata: abilitare `improv-serial` (riga commentata nei file delle schede) per impostare il Wi-Fi via USB da ESPHome Web.

## 28. PUNTI APERTI AGGIORNATI (v1.07)
1. Flashare il nuovo firmware (potenza 17 dBm) e verificare nel log che compaia `Connected`/IP; se resta `Association Expired`, provare le impostazioni del router elencate nel §27.
2. Mandare la riga `RC522 trovato, VersionReg=0x..` (o l'errore) dal log di avvio.
3. Prova con bobina Bambu (`Bambu tag: ...`, LED verde) e con tag NTAG OpenSpool.
4. LAN Mode + Developer Mode sulla A1; prova dello slot sulla A1+BMCU (ams_id 0 / tray_id 0-3 da confermare).
5. Eventuale `improv-serial`, pull request verso spuder/OpenSpool (solo su richiesta), scrittura NDEF con RC522 (non implementata).
(Sostituisce il §26.)

## 29. WI-FI ANCORA NON ASSOCIATO CON 17 dBm — improv-serial — NOVITÀ v1.08 (2026-12-03)
Log inviato dall'utente con il firmware a 17 dBm (22:18-22:19): la scheda vede `Xiaomi_1C92` con segnale pieno (▂▄▆█) ma la connessione continua a fallire con esiti diversi dal primo test: `Connection timeout` (dopo 30 s), `Association Leave`, `Auth Expired`, `Auth Leave`. Compare anche `rc522_nfc took a long time for an operation (108 ms)` (una volta, probabilmente l'inizializzazione in setup(); il limite consigliato da ESPHome è 30 ms; non è stata verificata la durata di update()).
Conclusione: la sola potenza non era (o non era la sola) causa. Il router sembra rifiutare o ignorare le richieste in modo incostante. Ipotesi, NON verificate: (a) il telefono dell'utente era collegato al punto di accesso "OpenSpool" mentre la scheda provava il router: l'ESP32 ha una sola radio, il punto di accesso sta su un canale fisso e la ricerca del router può saltare tra canali e fallire; (b) router Xiaomi con Wi-Fi 6 / WPA3-PMF / canale automatico incompatibile con l'ESP32-S2; (c) credenziali salvate male dal portale.
Correzione fatta (strada che evita il punto di accesso): `lolin_s2_mini_rc522.yaml` v1.02: `improv-serial` abilitato (prima commentato). Così il Wi-Fi si imposta via USB da ESPHome Web. Compilato: OK, flash 1.220.177 B (66,5 %; +7.092 B rispetto a 1.213.085), nel codice generato c'è `ImprovSerialComponent`. NON provato su scheda: da verificare che con la porta USB nativa dell'S2 mini (usata anche dal logger) ESPHome Web offra il pulsante per impostare il Wi-Fi.
Prove diagnostiche consigliate (senza riflashare): (1) staccare telefono e PC dalla rete "OpenSpool" e aspettare un minuto; (2) creare un hotspot a 2,4 GHz dal telefono con nome e password semplici e provare a collegare la scheda a quello: se si collega, il problema è il router Xiaomi, non la scheda; (3) sul router: 2,4 GHz in WPA2-PSK (AES) soltanto, canale fisso 1-11, larghezza 20 MHz, Wi-Fi 6 disattivato sul 2,4 GHz, niente WPA3/PMF obbligatorio, niente filtro MAC.

## 31. PRIMA LETTURA REALE DI UN TAG BAMBU — VERIFICATA SU HARDWARE (2026-12-03)
Log inviato dall'utente (22:20:59-22:21:00), scheda S2 mini + RC522, firmware con potenza 17 dBm: `Bambu tag: PETG (PETG Matte) id=GFG03 peso=1000g diametro=1.75mm`; `Nuovo tag '9E-7A-AD-96' (SAK 0x08)`; payload JSON generato: `{"version":"1.0","protocol":"openspool","color_hex":"7F7E83FF","type":"PETG","min_temp":230,"max_temp":260,"brand":"Bambu","tray_info_idx":"GFG03","sub_brand":"PETG Matte","source":"bambu_rfid"}`; il filtro di "NFC Raw Data" ha ricevuto lo stesso JSON.
Cosa risulta VERIFICATO su hardware reale (prima erano solo ipotesi o prove su PC):
- il driver `rc522_nfc` comunica con il RC522 e seleziona un tag MiFare Classic (UID 4 byte, SAK 0x08);
- la derivazione HKDF-SHA256 delle chiavi A dall'UID (salt `9a759cf2c4f7caff222cb9769b41bc96`, info `RFID-A\0`) e la mappatura chiave i-esima → settore i sono corrette: l'autenticazione dei settori 0 e 1 è riuscita su un tag Bambu vero;
- il layout dei blocchi 1, 2, 4, 5, 6 è corretto e i valori sono plausibili: material id `GFG03` (blocco 1), tipo `PETG` (blocco 2), tipo dettagliato `PETG Matte` (blocco 4), peso 1000 g e diametro 1,75 mm (float32) nel blocco 5, colore RGBA `7F7E83FF` (grigio), hotend 230-260 °C nel blocco 6 (min 230, max 260, come da decodifica `bambu_tag.h`);
- il percorso on_tag → JSON OpenSpool sintetico → `NFC Raw Data` funziona. Chiude i punti aperti sulla mappatura chiave→settore e sul diametro float32 (valore plausibile 1,75).
NON ancora verificato: l'invio MQTT alla stampante (la scheda non è ancora collegata al Wi-Fi), il LED verde (non visibile nel log inviato), il comportamento della A1+BMCU con ams_id 0 / tray_id 0-3, la lettura di tag NTAG OpenSpool, il rilevamento della rimozione del tag (`on_tag_removed`), la versione PN532. Non verificato nemmeno che il colore 7F7E83 e le temperature 230-260 coincidano con quelli dichiarati dal produttore per quella bobina.

## 30. PUNTI APERTI AGGIORNATI (v1.08)
1. Flashare il firmware con improv-serial, impostare il Wi-Fi via USB da ESPHome Web (o provare l'hotspot del telefono) e mandare il log: cerco l'IP assegnato.
2. (Fatto in parte) La lettura del tag Bambu funziona (§31); manca ancora la riga `RC522 trovato, VersionReg=0x..` del log di avvio.
3. Controllare il LED verde dopo la lettura; provare un tag NTAG OpenSpool e la rimozione del tag (`on_tag_removed`).
4. LAN Mode + Developer Mode sulla A1; prova dello slot sulla A1+BMCU (ams_id 0 / tray_id 0-3 da confermare).
5. Se il router resta il problema: impostazioni router del §29; eventuale potenza Wi-Fi di nuovo a 10 (da provare solo se compaiono riavvii).
6. Eventuale pull request verso spuder/OpenSpool (solo su richiesta); scrittura NDEF con RC522 (non implementata).
(Sostituisce il §28.)

## 32. WI-FI: STESSO ERRORE SU UN ALTRO ROUTER; PORTING A ESPHOME 2026.11.2 — NOVITÀ v1.09 (2026-12-03)
Fatti dichiarati dall'utente / dal log:
- Il router di casa è un Fastweb FASTGate 7 con SSID `Xiaomi_1C92` (nome tenuto uguale a quello di un vecchio router per non riconfigurare i dispositivi).
- L'utente ha provato un secondo router/rete (`Xiaomi_1C92-PT`, BSSID 9C:C7:A6:18:FA:43, segnale pieno) con il firmware a 17 dBm: stesso errore (`Connection timeout` dopo 30 s, `Association Leave`, `Auth Leave`). Quindi il problema NON è il router FASTGate: la causa va cercata nella scheda o nel firmware (ipotesi non verificate: stack Wi-Fi di ESP-IDF della versione ESPHome 2025.8.1, alimentazione/antenna della S2 mini, punto di accesso OpenSpool attivo insieme alla connessione). Nel log compare anche `light took a long time for an operation (106 ms)`.
- Nel log incollato dall'utente c'era la password in chiaro: non va registrata in nessun documento (non lo è stata).
- Domanda dell'utente: perché il firmware è compilato con una versione di ESPHome così vecchia (2025.8.1)? Risposta: è la versione fissata dal progetto originale (`.github/workflows/esphome.yaml`, `common_base.yaml` `min_version: 2025.8.1`). La più recente su PyPI è 2026.11.2.
Lavoro fatto (verificato con compilazione):
- ESPHome 2026.11.2 NON compilava la configurazione. Errori trovati e corretti: (1) lo script `set_led_breathing_green` usava l'effetto 'Breathing Green' che non esisteva (errore preesistente del progetto originale, non controllato da 2025.8.1): aggiunto l'effetto in `conf.d/led-external.yaml`; (2) `esphome::light::ESPColor` non esiste più: sostituito con `Color`; (3) i 6 campi select template (`bambu_model`, `bambu_target_slot`, `filament_brand`, `filament_color`, `filament_type`, `filament_variant`) non hanno più il membro `.state` nella 2026.x (c'è `current_option()`): aggiunta in `firmware/bambu.h` la funzione di compatibilità `bambulabs::sel_state(id(x))`, che usa `current_option()` se esiste e `.state` altrimenti; sostituiti tutti gli usi `id(x).state` e `id(x).state.c_str()` (ora si passa una std::string, copiata da ArduinoJson: evita puntatori a un temporaneo) in `conf.d/automation.yaml`, `filament.yaml`, `pn532_rfid-solo.yaml`, `rc522_rfid-solo.yaml`. Il codice precedente non è stato lasciato come commento riga per riga (sono circa 40 sostituzioni meccaniche dello stesso tipo): prima `id(filament_brand).state.c_str()`, ora `bambulabs::sel_state(id(filament_brand))`.
- Misure: `lolin_s2_mini_rc522.yaml` con ESPHome 2026.11.2: build OK, flash 1.108.042 B (60,4 %), RAM 129.560 B (75,3 %). Con ESPHome 2025.8.1 (stesse modifiche): `lolin_s2_mini_rc522` OK, flash 1.221.549 B (66,6 %); `lolin_s2_mini` (PN532) OK, flash 1.226.025 B (66,8 %). Quindi il codice compila con entrambe le versioni. Non compilate con la 2026.11.2: PN532 S2, S3, DevKitC.
- Avviso residuo ESPHome 2026: `rgb_order` del LED è deprecato (`channel_colors: GRB`, rimozione prevista 2027.3.0): non cambiato, perché la 2025.8.1 non conosce `channel_colors`.
- Il firmware con la 2026.11.2 è stato consegnato all'utente come `firmware_rc522_s2mini_esphome2026.11.2.factory.bin` (file nella cartella di lavoro della sessione, non nel repo).
NON provato su scheda: se il Wi-Fi si associa con la 2026.11.2; nessun comportamento a runtime (lettura tag, MQTT, LED, select) è stato verificato con la nuova versione; i select e i JSON dipendono dalla funzione `sel_state` appena scritta.
Rollback: `git revert` del commit v1.09; oppure continuare a compilare con ESPHome 2025.8.1 (compila ancora).

## 33. PUNTI APERTI AGGIORNATI (v1.09)
1. Flashare il firmware compilato con ESPHome 2026.11.2 (`firmware_rc522_s2mini_esphome2026.11.2.factory.bin`) e dire se il Wi-Fi si associa; inviare il log di avvio completo (con la riga `RC522 trovato, VersionReg=0x..`).
2. Se non si associa nemmeno così: provare improv-serial da ESPHome Web, un'altra S2 mini/alimentazione/cavo USB, la potenza Wi-Fi a 10 dBm, `power_save_mode: none`, o scollegare tutto dal RC522 per escludere cali di tensione.
3. Dopo il Wi-Fi: LAN Mode + Developer Mode sulla A1, prova MQTT con "Slot 1" (ams_id 0 / tray_id 0-3 da confermare sulla BMCU), LED verde, tag NTAG OpenSpool, rimozione tag.
4. Controllare a runtime i select dopo il porting (`sel_state`); compilare con la 2026.11.2 anche le altre varianti.
5. Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §30.)

## 34. WI-FI ASSOCIATO CON ESPHOME 2026.11.2; BUG NEI LOG DEI SELECT — NOVITÀ v1.10 (2026-12-03)
Log inviato dall'utente (23:29:36-23:29:46) con il firmware compilato con ESPHome 2026.11.2:
- VERIFICATO su hardware: `RC522 trovato, VersionReg=0x88` (RC522 reale, chiude il punto aperto sulla riga di avvio); `setup() finished successfully!`; ESPHome 2026.11.2, progetto spuder.openspool 1.21.2, chip ESP32-S2 rev1.0.
- VERIFICATO: il Wi-Fi si associa. Rete usata: l'hotspot del telefono dell'utente (SSID `motorola edge 20`, canale 6, -47 dB): primo tentativo `Auth Expired`, secondo tentativo `Connected` (dopo circa 3 s). Con ESPHome 2025.8.1 lo stesso tipo di rete (hotspot, altro router) non si associava mai. Conclusione (ipotesi forte, non provata a fondo): la causa era lo stack Wi-Fi/ESP-IDF della versione 2025.8.1. NON ancora provato: la rete di casa (FASTGate 7, SSID `Xiaomi_1C92`) con la 2026.11.2.
- Log: `Missing Bambu Credentials, skipping mqtt connect` = normale finché non si inseriscono IP, numero di serie e codice LAN della stampante nella pagina web (`openspool-4b3638.local`).
- Il LED RMT non ha più dato l'avviso di 100 ms.
Bug trovato nel porting v1.09 e corretto: nei log all'avvio compaiono caratteri illeggibili (`Unknown temperatures for ABS: H��?`, `Color ��?`). Causa: nelle righe `ESP_LOG*("%s", ...)` avevo passato a `%s` direttamente la std::string di `bambulabs::sel_state(...)` (tolto `.c_str()`): comportamento indefinito. Prima (v1.09): `bambulabs::sel_state(id(filament_color))`; ora: `bambulabs::sel_state(id(filament_color)).c_str()` in tutte le 12 righe di log in `conf.d/filament.yaml` (1) e `conf.d/automation.yaml` (11). Gli usi dentro JSON (`root["brand"]`, `print["tray_type"]`) usano la std::string e sono corretti (ArduinoJson la copia). Compilato: build OK con ESPHome 2026.11.2, flash 1.108.042 B (60,4 %). Non ricompilato con 2025.8.1 dopo questa correzione (modifica solo di formato dei log). Non ancora verificato a runtime il nuovo testo dei log.
Nota: `Unknown temperatures for ABS` all'avvio è un avviso preesistente del progetto originale (marca 'Generic' senza temperature predefinite), non un errore del porting.
Firmware consegnato: `firmware_rc522_s2mini_esphome2026.11.2_v2.factory.bin` (cartella di lavoro della sessione, non nel repo).

## 35. PUNTI APERTI AGGIORNATI (v1.10)
1. Flashare il firmware v2 (2026.11.2, log corretti) e provare la rete di casa (FASTGate 7): se non si associa, impostare il router come da §29 (WPA2 AES, canale 1-11, 20 MHz, bande separate).
2. Aprire `openspool-4b3638.local` (o l'IP dal router), inserire IP, numero di serie e codice LAN della stampante (la A1 deve avere LAN Mode + Developer Mode), scegliere "Slot 1" e leggere una bobina: verificare MQTT (ams_id 0 / tray_id 0-3 sulla BMCU), LED verde, rimozione tag, tag NTAG OpenSpool.
3. Verificare a runtime i select dopo il porting (`sel_state`) e il testo dei log.
4. Compilare con la 2026.11.2 anche PN532 S2, S3 e DevKitC.
5. Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §33.)

## 36. FASTGATE 7: PROVE WI-FI E DATI DEL ROUTER — NOVITÀ v1.11 (2026-12-03)
Dati del router dichiarati dall'utente (numero di serie del router volutamente NON registrato): firmware `23.2.0638_FW_028_DGM434B`, hardware `DGM434BFWB` (Fastweb FASTGate 7), driver wireless 2,4 GHz `8.2.1.4`, attivo da 14 giorni senza riavvio. Il riavvio del router non è mai stato provato (da fare).
Prove fatte con ESPHome 2026.11.2 e scheda S2 mini + RC522 (log dell'utente):
- Hotspot del telefono (`motorola edge 20`, canale 6, -47 dB): Wi-Fi associato (al secondo tentativo).
- FASTGate 7 `Xiaomi_1C92` (BSSID 8A:D8:A4:0E:BB:E6, canale 10, da -67 a -60 dB): NON si associa. Tre prove: (1) durante la configurazione dal portale con il telefono collegato a OpenSpool: `Connection timeout`, `Association Leave`; (2) dopo riavvio, senza telefono collegato: `Association Expired`, poi `Connection timeout` (smentita l'ipotesi che il punto di accesso/portale fosse la causa); (3) l'utente dichiara WPA3 disattivato e reti 2,4 e 5 GHz separate dall'inizio.
- Parametri radio di ESPHome 2026.11.2 `power_save_mode`, `enable_btm`, `enable_rrm` sono già ai valori utili (NONE, false, false): cambiarli non ha effetto (verificato nel codice generato); modifica annullata, nessun commit.
- Compilato un firmware di prova locale con SSID e password del router scritti dentro (file `firmware_rc522_s2mini_CASA_PRIVATO.factory.bin`, solo nella cartella di lavoro della sessione, contiene la password, NON nel repo; il file di configurazione usato è stato cancellato). Esito su scheda: non ancora noto.
Da provare sul router (una modifica alla volta): canale fisso 6 (ora 10), larghezza 20 MHz, modalità solo 802.11 b/g/n, WPA2-PSK solo AES, PMF disattivato, nessun filtro MAC/limite client, riavvio del router, rete ospiti 2,4 GHz.

## 37. PUNTI APERTI AGGIORNATI (v1.11)
1. Flashare il firmware di prova con credenziali incorporate e inviare il log (senza password).
2. Se non si associa: impostazioni del router del §36 e riavvio del router.
3. Dopo il Wi-Fi: IP, numero di serie e codice LAN della stampante, LAN Mode + Developer Mode sulla A1, "Slot 1", MQTT, ams_id 0 / tray_id 0-3 sulla BMCU, LED verde, rimozione tag, tag NTAG.
4. Compilare con la 2026.11.2 anche PN532 S2, S3, DevKitC. Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §35.)

## 38. WI-FI DI CASA RISOLTO RIAVVIANDO IL ROUTER — NOVITÀ v1.12 (2026-12-04)
Dichiarazione dell'utente: la scheda si collega al Wi-Fi di casa dopo aver riavviato il router (Fastweb Seven / FASTGate 7, `Xiaomi_1C92`, acceso da 14 giorni). Non è stato inviato il log con l'IP assegnato: l'esito è quindi riferito dall'utente, non verificato da log. L'utente ritiene si tratti di un bug del router, perché gli è già capitato con altri dispositivi.
Cosa ne deriva:
- La causa dei fallimenti con il router di casa (`Association Expired`, `Connection timeout`, `Association Leave`, `Auth Leave`) era lo stato del router (non riavviato da 14 giorni), non le sue impostazioni (WPA3 già disattivato, 2,4 e 5 GHz separate) né il portale OpenSpool (ipotesi smentita nel §36).
- NON è noto quale firmware fosse sulla scheda al momento della prova (v2 con ESPHome 2026.11.2 oppure il firmware di prova con credenziali incorporate): l'utente non l'ha detto.
- Resta NON provato se ESPHome 2025.8.1 si sarebbe collegato al router dopo il riavvio: la conclusione del §34 («la causa era la versione 2025.8.1») era un'ipotesi ed è ora indebolita, perché il fallimento con il router di casa dipendeva dal router. Quello che è verificato: con la 2026.11.2 l'associazione a un hotspot del telefono funziona; con la 2025.8.1 non si è mai associata, ma su reti per le quali il router poteva essere in stato anomalo.
- Il firmware di prova con credenziali incorporate (`firmware_rc522_s2mini_CASA_PRIVATO.factory.bin`, contiene la password) non serve più e va cancellato dal PC dell'utente; resta solo nella cartella di lavoro della sessione. Nel repo non ci sono credenziali.
- Pista: il Seven (Wi-Fi 7) ha in "Avanzate > Rete Wi-Fi" le opzioni "Rete compatibile" (declassa a Wi-Fi 6) e "Rete personalizzata" per dispositivi IoT (guida Fastweb): da usare se il problema si ripresenta.

## 39. PUNTI APERTI AGGIORNATI (v1.12)
1. Inserire nella pagina web della scheda (`openspool-4b3638.local` o IP dal router) IP, numero di serie e codice LAN della stampante (A1 con LAN Mode + Developer Mode); scegliere "Slot 1" e leggere una bobina. Verificare MQTT, ams_id 0 / tray_id 0-3 sulla BMCU, LED verde, rimozione tag, tag NTAG OpenSpool.
2. Mandare un log con l'IP assegnato dal router (non inviato) e dire quale firmware è sulla scheda.
3. Se l'errore `Association Expired` ritorna: riavviare il router, poi "Rete compatibile"/"Rete personalizzata" del Seven.
4. Compilare con la 2026.11.2 anche PN532 S2, S3, DevKitC; opzionale: provare di nuovo la 2025.8.1 per capire se la versione contava. Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §37.)

## 40. IDENTITÀ DEL FORK NEL FIRMWARE — NOVITÀ v1.13 (2026-12-04)
Richiesta dell'utente: i campi mDNS `project_name = spuder.openspool`, `project_version = 1.21.2`, `package_import_url = github://spuder/openspool/firmware/lolin_s2_mini_rc522.yaml@main` (visti nel log) erano ancora quelli del progetto originale.
Modifiche (righe precedenti lasciate come commento datato):
- `firmware/common_base.yaml`: `project.name` da `spuder.openspool` a `chicco83.openspool`; `project.version` da `${version}` (1.21.2) a `${version}-bambu.1` → `1.21.2-bambu.1`. La sostituzione `version` in `conf.d/version.yaml` NON è stata toccata (nel progetto originale la aggiorna la pipeline di rilascio). Il suffisso `-bambu.N` va incrementato a ogni versione del fork che si distribuisce.
- `package_import_url` in `lolin_s2_mini.yaml`, `lolin_s2_mini_rc522.yaml`, `lolin_s3_mini.yaml`, `lolin_s3_mini_rc522.yaml`, `esp32-s3-devkitc-1.yaml`: da `github://spuder/openspool/firmware/<file>@main` a `github://chicco83/OpenSpool/firmware/<file>@main`. Serve all'adozione del dispositivo in ESPHome Dashboard.
Non toccati: `conf.d/update.yaml` (tutto commentato, punta a spuder/openspool: se si riattiva va cambiato), la pipeline `.github/workflows/esphome.yaml`, i testi dei documenti sul progetto originale.
Verifica: compilato `lolin_s2_mini_rc522.yaml` con ESPHome 2026.11.2: build OK, flash 1.108.070 B (60,4 %); nel codice generato `project: name: chicco83.openspool` e `set_package_import_url("github://chicco83/OpenSpool/firmware/lolin_s2_mini_rc522.yaml@main")`. Non compilate le altre quattro varianti dopo la modifica (cambia solo il testo dell'URL). Non provato su scheda (mDNS e adozione nel Dashboard). Rischio noto: cambiando nome progetto una scheda già in rete può comparire come dispositivo nuovo nel Dashboard/Home Assistant.
Firmware consegnato: `firmware_rc522_s2mini_esphome2026.11.2_v4.factory.bin` (cartella di lavoro della sessione).

## 41. PUNTI APERTI AGGIORNATI (v1.13)
1. Flashare il firmware v4 e verificare nel log mDNS `project_name = chicco83.openspool`, `project_version = 1.21.2-bambu.1`.
2. Inserire IP, numero di serie e codice LAN della stampante (A1 con LAN Mode + Developer Mode), "Slot 1", leggere una bobina: MQTT, ams_id 0 / tray_id 0-3 sulla BMCU, LED verde, rimozione tag, tag NTAG.
3. Mandare un log con l'IP assegnato dal router.
4. Compilare le altre varianti (PN532, S3) con le nuove etichette; decidere se aggiornare la pipeline di rilascio e `update.yaml`. Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §39.)

## 42. RITORNO AL CONFIG FLASHATO (17 dBm + improv-serial, ESPHome 2025.8.1) — NOVITÀ v1.14 (2026-12-04)
Richiesta dell'utente: «ho flashato la versione con 17 dB e wifi usb. ripartiamo da quel config. cancella le varianti successive».
Fatto: la cartella `firmware/` è stata riportata esattamente allo stato del commit `7ef7966` (config `lolin_s2_mini_rc522.yaml` v1.02: `wifi: output_power: 17`, improv-serial attivo), con un NUOVO commit (nessuna riscrittura della storia, nessun force push: i commit precedenti restano nella cronologia di git e si possono ripristinare con `git revert` del commit di ritorno). Verificato: `git diff 7ef7966 -- firmware` vuoto dopo il ritorno; compilazione con ESPHome 2025.8.1: build OK, flash 1.220.177 B (66,5 %), nel codice generato `set_output_power(17.0f)` e `ImprovSerialComponent`.
SUPERATO il 2026-12-04 dalla decisione dell'utente di ripartire dal config 17 dBm + improv-serial (con la ragione: è quello che ha sul dispositivo), e quindi rimosso dal codice, ma descritto sopra (§32-§41) come storia:
- porting a ESPHome 2026.11.2 (`bambulabs::sel_state`, effetto 'Breathing Green', `Color`, `.c_str()` nei log): non più nel codice; la configurazione è tornata a compilare solo con ESPHome 2025.8.1 (con la 2026.11.2 fallisce come descritto nel §32);
- identità del fork nel firmware (`project.name` `chicco83.openspool`, `project.version` `1.21.2-bambu.1`, `package_import_url` su chicco83/OpenSpool): non più nel codice; il firmware si presenta di nuovo come `spuder.openspool` `1.21.2` e con gli URL di spuder. Il punto che i campi andavano cambiati resta aperto (dichiarato dall'utente nel messaggio «questi campi non dovremmo cambiarli?»);
- il fix dei caratteri illeggibili nei log dei select riguardava solo il porting e non serve più.
Cosa è rimasto invariato: lettura tag Bambu, scelta slot, RC522 (tutto quello fino a `7ef7966`); i file `.bin` di prova creati dopo (2026.11.2 v1-v4 e quello con credenziali incorporate) sono stati cancellati dalla cartella di lavoro della sessione; l'utente deve cancellare dal proprio PC quello con credenziali.
Nota di verità: la scheda dell'utente oggi si collega al Wi-Fi di casa dopo il riavvio del router con il firmware 17 dBm + improv-serial (2025.8.1); la differenza tra le versioni ESPHome non è stata provata.

## 43. PUNTI APERTI AGGIORNATI (v1.14)
1. Inserire IP, numero di serie e codice LAN della stampante (A1 con LAN Mode + Developer Mode) nella pagina della scheda; "Slot 1"; leggere una bobina: MQTT, ams_id 0 / tray_id 0-3 sulla BMCU, LED verde, rimozione tag, tag NTAG. Inviare il log.
2. Inviare un log con l'IP assegnato dal router.
3. Decidere se cambiare l'identità del fork nel firmware (`project.name`, versione, URL), facendola su questo config e compilando con 2025.8.1.
4. Compilare le varianti PN532/S3 e riprendere la 2026.11.2 solo se serve (il porting è nella cronologia git, commit `8d49040`, `dd2e00b`, `7170813`). Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §41.)

## 44. PORTING A ESPHOME 2026.11.2 RIPRISTINATO — NOVITÀ v1.15 (2026-12-04)
Richiesta dell'utente: «sei stato troppo frettoloso. voglio mantenere il porting con l'ultima versione di esphome». Errore mio nel §42: avevo interpretato «ripartiamo da quel config. cancella le varianti successive» come ritorno del codice al commit `7ef7966` (ESPHome 2025.8.1), togliendo il porting. L'utente intendeva solo ripartire dal config con 17 dBm + improv-serial, tenendo il porting; l'ambiguità andava chiesta prima di cancellare codice.
Fatto: `firmware/` ripristinato esattamente allo stato del commit `7170813` (porting a ESPHome 2026.11.2 con `bambulabs::sel_state`, effetto 'Breathing Green', `Color`, `.c_str()` nei log, identità del fork `chicco83.openspool` / `1.21.2-bambu.1` / URL chicco83/OpenSpool, `lolin_s2_mini_rc522.yaml` v1.02 con `output_power: 17` e improv-serial), con un nuovo commit (nessun force push). Verifica: `git diff 7170813 -- firmware` vuoto; compilazione `lolin_s2_mini_rc522.yaml` con ESPHome 2026.11.2: build OK, flash 1.108.070 B (60,4 %); `sel_state` presente in `bambu.h`.
Il §42 (ritorno a `7ef7966`) è SUPERATO il 2026-12-04 da questa decisione dell'utente (perché: voleva mantenere il porting), e resta scritto come storia. Il firmware consegnato è `firmware_rc522_s2mini_esphome2026.11.2_v5.factory.bin` (identico nel codice alla v4: 2026.11.2 + identità fork). Non provato su scheda: la v5/v4 (il log del §34 era della v2).
Non è stato chiarito cosa intendesse l'utente per «varianti successive» da cancellare: ho cancellato dalla cartella di lavoro solo i `.bin` di prova creati dopo la v2 (i `.bin` v1-v4 e quello con credenziali incorporate); nel repo non c'è stata nessuna rimozione. Da chiedere se intendeva altro.

## 45. PUNTI APERTI AGGIORNATI (v1.15)
1. Chiarire cosa dovevano essere le «varianti successive» da cancellare (nessuna cancellazione nel repo).
2. Flashare la v5 (2026.11.2) e controllare nel log mDNS `project_name = chicco83.openspool` / `1.21.2-bambu.1`.
3. Inserire IP, numero di serie e codice LAN della stampante (A1 con LAN Mode + Developer Mode), "Slot 1", leggere una bobina: MQTT, ams_id 0 / tray_id 0-3 sulla BMCU, LED verde, rimozione tag, tag NTAG; inviare il log con l'IP assegnato dal router.
4. Compilare con la 2026.11.2 le varianti PN532 e S3. Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §43.)

## 46. AMBITO DEL FORK: SOLO RC522 SU S2 MINI — NOVITÀ v1.16 (2026-12-04)
Decisione dell'utente: «manteniamo il nostro fork solo per rc522». Chiarita con due domande (risposte dell'utente): (1) cosa togliere: «Nulla, solo documentare»; (2) quali schede RC522 restano: «Solo S2 mini».
Regola da ora: il fork supporta, compila e testa solo `firmware/lolin_s2_mini_rc522.yaml` (lettore RC522, scheda Lolin S2 mini, ESPHome 2026.11.2). Nessun file è stato cancellato: restano nel repo, NON mantenuti e NON verificati dopo il porting a ESPHome 2026.11.2: le varianti PN532 (`lolin_s2_mini.yaml`, `lolin_s3_mini.yaml`, `esp32-s3-devkitc-1.yaml`, `common.yaml`, `conf.d/pn532_rfid-solo.yaml`, `conf.d/pn532_rfid-ams.yaml`, `components/pn532`) e la variante `lolin_s3_mini_rc522.yaml`. Verificato in precedenza solo con ESPHome 2025.8.1 (prima del porting) la compilazione di S2 PN532, S3 e DevKitC; il porting ha modificato `conf.d/pn532_rfid-solo.yaml` e `automation.yaml` (condivisi) senza ricompilare quelle varianti.
Non toccata la pipeline `.github/workflows/esphome.yaml` (compila le schede originali con ESPHome 2025.8.1): potrebbe fallire sul fork; non verificato.
CLAUDE.md aggiornato con la regola. Se in futuro si vuole togliere il codice PN532 o ricompilare le altre schede, va deciso esplicitamente.

## 47. PUNTI APERTI AGGIORNATI (v1.16)
1. Flashare la v5 (2026.11.2, identità fork) e controllare nel log mDNS `chicco83.openspool` / `1.21.2-bambu.1`.
2. Inserire IP, numero di serie e codice LAN della stampante (A1 con LAN Mode + Developer Mode), "Slot 1", leggere una bobina: MQTT, ams_id 0 / tray_id 0-3 sulla BMCU, LED verde, rimozione tag, tag NTAG; inviare il log con l'IP assegnato dal router.
3. Decidere cosa fare della pipeline `.github/workflows/esphome.yaml` e di `conf.d/update.yaml` (puntano al progetto originale). Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §45.)

## 48. LAN MODE / DEVELOPER MODE E ALTERNATIVA «ESP COME AMS» — RICERCA ONLINE — NOVITÀ v1.17 (2026-12-04)
Dichiarazione dell'utente (testo Bambu citato da lui): «All other Bambu Printers and X1C printers running firmware older than 1.08.05.xx do not need to enable Developer Mode». Conseguenza: sulla A1 con firmware PIÙ VECCHIO di 1.08.05 basta la LAN Mode; con firmware 1.08.05 o più nuovo servono LAN Mode + Developer Mode (corregge i punti aperti precedenti che li davano sempre entrambi). La versione del firmware della A1 dell'utente NON è nota (da chiedere).
Domanda dell'utente: si può evitare la LAN Mode e far comunicare l'ESP come un vero AMS tramite la porta dedicata della stampante? Ricerca (web, fonti non ufficiali Bambu):
- NON trovata alcuna specifica pubblica del protocollo del bus AMS (UART/RS485, baud, pinout, frame) né un'implementazione ESP32 documentata. Le ricerche hanno dato solo: README e saggio del progetto community BMCU-C-PJARCZAK (github.com/jarczakpawel/BMCU-C-PJARCZAK), una petizione che chiede a Bambu di pubblicare il protocollo, la pagina Bambu dell'AMS lite e il cavo a 4 pin.
- Il saggio d'opinione dell'autore BMCU cita due frame, `0x040D` (certificazione del dispositivo) e `0x040E` (autorizzazione, la stampante invia un messaggio casuale da firmare), e un «Authorization Control System» annunciato da Bambu il 16/01/2025 (copre avvio stampa da LAN/cloud, impostazioni AMS, calibrazioni, aggiornamenti firmware). È un'opinione, non documentazione Bambu verificata.
- Il README BMCU dice per A1/A1 mini: la stampante deve essere configurata come AMS, non AMS Lite; tabella: A1/A1 mini 01.05.00.00-01.07.02.00 «Works normally», >= 01.08.00.00 «Works» con errore di compatibilità nello slicer (consigliato OrcaStudio); raccomanda di non aggiornare il firmware della stampante con la BMCU collegata e di non collegare/scollegare la BMCU a stampante accesa. Nessuna delle pagine dice se la BMCU invia tipo/colore/temperatura del filamento senza MQTT.
- La A1 supporta un solo AMS lite (4 colori).
Conclusione (non provata): nessuna strada documentata per sostituire la LAN Mode con l'ESP sul bus AMS; l'ESP userebbe la porta già occupata dalla BMCU e servirebbero protocollo e firme non pubblici. Resta il percorso attuale: MQTT in LAN Mode (`ams_filament_setting`). Possibile effetto del «Authorization Control System» sul comando `ams_filament_setting` in LAN Mode: NON verificato.
Nota per gli id: se la A1 con BMCU è configurata come AMS (non AMS Lite), verificare sul campo ams_id / tray_id (0 / 0-3 sono ipotesi).

## 49. PUNTI APERTI AGGIORNATI (v1.17)
1. Dire la versione del firmware della A1 (Impostazioni > Dispositivo): <1.08.05 solo LAN Mode; >=1.08.05 anche Developer Mode.
2. Flashare la v5 e controllare nel log mDNS `chicco83.openspool` / `1.21.2-bambu.1`.
3. Inserire IP, numero di serie e codice LAN, "Slot 1", leggere una bobina: MQTT, ams_id/tray_id sulla BMCU, LED verde, rimozione tag, tag NTAG; inviare il log con l'IP del router.
4. Decidere su pipeline `.github/workflows/esphome.yaml` e `conf.d/update.yaml`. Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §47.)

## 50. LED A BORDO (GPIO15) E PULSANTE CHE CAMBIA SLOT — NOVITÀ v1.18 (2026-12-04)
Richieste dell'utente: «proviamo il led sulla scheda» e «mappalo sul pulsante della scheda stessa» (cambio slot con il pulsante della scheda). Premessa chiarita: il LED rosso che l'utente vede è sul lettore RC522 (alimentazione, non controllabile); la striscia NeoPixel esterna su GPIO16 non è collegata, quindi i riferimenti precedenti al LED verde valevano solo con la striscia.
Modifiche al firmware (tutte compilate, NON provate su scheda):
- Nuovo `firmware/conf.d/onboard_led.yaml` v1.00: output GPIO15 (LED singolo della Lolin S2 mini; livello alto = acceso, DA VERIFICARE sulla scheda), script `onboard_blink(n, on_ms, off_ms)` e `onboard_show_slot(slot)`. Incluso da `common_base.yaml` (quindi presente in tutte le varianti: la scelta è stata fatta perché un `select` senza `platform` non si può fondere per id tra pacchetti).
- Segnali del LED: cambio slot (menu «Target Slot» o pulsante): Slot 1-4 = 1-4 lampeggi (200 ms acceso, 250 ms spento); External spool = 1 accensione lunga (800 ms); tag letto e valido: acceso fisso 1,5 s; errore/tag non riconosciuto: 5 lampeggi rapidi (100 ms). Aggiunta `on_value` al select `bambu_target_slot` in `conf.d/bambu_printer.yaml` e due chiamate in `conf.d/rc522_rfid-solo.yaml` accanto a `set_led_green` / `set_led_red`.
- `conf.d/button.yaml` (pulsante BOOT della scheda, GPIO0): PRIMA: pressione breve = solo un log, 10 s = cancella il Wi-Fi. ORA: rilascio entro circa 2 s = `select.next` su `bambu_target_slot` con ciclo (External spool → Slot 1 → 2 → 3 → 4 → External spool); tra 3 e 9 s nessuna azione; da 10 s cancella il Wi-Fi (invariato). La riga vecchia è lasciata come commento datato. Il contatore conta secondi interi: un tocco <1 s dà durata 1, 1-2 s dà 2.
- Misure: build ESPHome 2026.11.2 OK, flash 1.110.642 B (60,5 %); nel codice generato `onboard_show_slot` richiamato dal select.
- Il PN532 e le altre varianti non sono mantenute (§46); contengono ora anche il LED a bordo e il pulsante, non ricompilate.
- Firmware consegnato: `firmware_rc522_s2mini_esphome2026.11.2_v6_led_pulsante.factory.bin`.
- Da verificare su scheda: che il LED su GPIO15 esista e si accenda con livello alto (altrimenti `inverted: true`); il numero di lampeggi; che il tocco del pulsante non scatti il reset (si scatta solo a 10 s); che dopo il cambio slot con il pulsante la pagina web mostri lo slot giusto; che un cambio di slot non invii nulla alla stampante (invia solo alla lettura di una bobina).

## 51. PUNTI APERTI AGGIORNATI (v1.18)
1. Flashare la v6 e provare: LED su GPIO15 (acceso a livello alto?), pulsante BOOT = slot successivo (lampeggi 1-4, lungo per External), tag valido = LED fisso 1,5 s.
2. Dire la versione del firmware della A1 (<1.08.05 solo LAN Mode; >=1.08.05 anche Developer Mode).
3. Inserire IP, numero di serie e codice LAN della stampante, scegliere lo slot, leggere una bobina: MQTT, ams_id/tray_id sulla BMCU, rimozione tag, tag NTAG; inviare il log con l'IP del router.
4. Eventuali alternative: 4 pulsanti o 4 lettori; striscia NeoPixel su GPIO16; pipeline `.github/workflows/esphome.yaml` e `conf.d/update.yaml`. Nessuna pull request verso spuder/OpenSpool, solo su richiesta.
(Sostituisce il §49.)

## STORICO MODIFICHE
- 2026-12-04 01:01 — v1.18: aggiunte le sezioni 50-51 (LED a bordo, pulsante che cambia slot). Prima (v1.17): nessun LED visibile senza striscia, slot solo da pagina web, pulsante = solo reset. Ora: LED GPIO15 e pulsante BOOT = slot successivo (compilato, non provato). Le sezioni 1-49 e la cronologia seguente sono quelle della v1.17, riportate per intero.
- 2026-12-04 00:20 — v1.17: aggiunte le sezioni 48-49 (LAN/Developer Mode, ricerca sull'alternativa «ESP come AMS»). Prima (v1.16): LAN Mode + Developer Mode sempre indicate insieme. Ora: dipende dal firmware della A1; alternativa AMS non fattibile con le informazioni trovate. Le sezioni 1-47 e la cronologia seguente sono quelle della v1.16, riportate per intero.
- 2026-12-04 00:18 — v1.16: aggiunte le sezioni 46-47 (ambito del fork: solo RC522 su S2 mini). Prima (v1.15): nessuna dichiarazione sull'ambito, tutte le varianti nel repo. Ora: solo `lolin_s2_mini_rc522.yaml` mantenuta, le altre restano nel repo non mantenute. Perché: decisione dell'utente. Le sezioni 1-45 e la cronologia seguente sono quelle della v1.15, riportate per intero.
- 2026-12-04 00:15 — v1.15: aggiunte le sezioni 44-45 (porting ripristinato). Prima (v1.14): codice a `7ef7966`, senza porting. Ora: codice a `7170813` (porting 2026.11.2 + identità fork). Perché: richiesta dell'utente. Le sezioni 1-43 e la cronologia seguente sono quelle della v1.14, riportate per intero.
- 2026-12-04 00:12 — v1.14: aggiunte le sezioni 42-43 (ritorno al config flashato). Prima (v1.13): codice con porting 2026.11.2 e identità del fork. Ora: codice a `7ef7966` + documenti completi (storia riportata per intero). Perché: richiesta dell'utente. Le sezioni 1-41 e la cronologia seguente sono quelle della v1.13, riportate per intero.
- 2026-12-04 00:08 — v1.13: aggiunte le sezioni 40-41 (identità del fork nel firmware). Prima (v1.12): `spuder.openspool`, `1.21.2`, URL di spuder. Ora: `chicco83.openspool`, `1.21.2-bambu.1`, URL chicco83/OpenSpool. Perché: richiesta dell'utente. Le sezioni 1-39 e la cronologia seguente sono quelle della v1.12, riportate per intero.
- 2026-12-04 00:05 — v1.12: aggiunte le sezioni 38-39 (Wi-Fi risolto riavviando il router). Prima (v1.11): causa Wi-Fi sconosciuta, ipotesi sul router/versione. Ora: risolto con il riavvio del router (dichiarato dall'utente), ipotesi sulla versione ESPHome indebolita. Le sezioni 1-37 e la cronologia seguente sono quelle della v1.11, riportate per intero.
- 2026-12-03 23:59 — v1.11: aggiunte le sezioni 36-37 (dati del FASTGate 7, esito delle prove Wi-Fi). Prima (v1.10): ipotesi del punto di accesso attivo. Ora: ipotesi smentita, router specifico, firmware di prova con credenziali. Le sezioni 1-35 e la cronologia seguente sono quelle della v1.10, riportate per intero.
- 2026-12-03 23:32 — v1.10: aggiunte le sezioni 34-35 (Wi-Fi associato con 2026.11.2, riga RC522 verificata, correzione dei log dei select). Prima (v1.09): Wi-Fi non associato, 2026.11.2 non provata su scheda, log con caratteri illeggibili. Ora: Wi-Fi associato su hotspot con la 2026.11.2, log corretti. Perché: nuovo log dell'utente. Le sezioni 1-33 e la cronologia seguente sono quelle della v1.09, riportate per intero.
- 2026-12-03 23:24 — v1.09: aggiunte le sezioni 32-33 (stesso errore Wi-Fi su altro router, porting a ESPHome 2026.11.2, compatibilità con 2025.8.1). Prima (v1.08): solo ESPHome 2025.8.1, firmware con Wi-Fi non associato e ipotesi sul router. Ora: la causa non è il router; la configurazione compila con 2025.8.1 e 2026.11.2. Perché: richiesta dell'utente dopo la domanda sulla versione. Le sezioni 1-31 e la cronologia seguente sono quelle della v1.08, riportate per intero.
- 2026-12-03 22:22 — v1.08: aggiunte le sezioni 29-30 (Wi-Fi ancora non associato, improv-serial). Prima (v1.07): potenza 17 dBm, esito non noto. Ora: esito noto (non basta), improv-serial abilitato in `lolin_s2_mini_rc522.yaml`. Perché: nuovo log dell'utente. Le sezioni 1-28 e la cronologia seguente sono quelle della v1.07, riportate per intero.
- 2026-12-03 22:11 — v1.07: aggiunte le sezioni 27-28 (primo avvio su hardware, problema Wi-Fi, potenza 17 dBm). Prima (v1.06): S2 mini RC522 con `output_power: 10`, mai avviata su hardware. Ora: avviata dall'utente, Wi-Fi non si associa; potenza portata a 17 dBm (da verificare). Le sezioni 1-26 e la cronologia seguente sono quelle della v1.06, riportate per intero.
- 2026-12-03 20:07 — v1.06: aggiunte le sezioni 25-26 (schema di cablaggio). Prima (v1.05): nessuno schema visuale, solo tabella nel MANUAL. Ora: SVG + PNG in `docs/`. Perché: richiesta dell'utente. Le sezioni 1-24 e la cronologia seguente sono quelle della v1.05, riportate per intero.
- 2026-12-03 20:04 — v1.05: aggiunte le sezioni 23-24 (lavoro su main). Prima (v1.04): sviluppo sul ramo `ccr-45e183f0-11ftg7`, `main` fermo a `c060a06`. Ora: `main` = `4cf0f72`, si lavora solo su `main`. Perché: richiesta dell'utente. Le sezioni 1-22 e la cronologia seguente sono quelle della v1.04, riportate per intero.
- 2026-11-30 12:44 — v1.04: aggiunte le sezioni 21-22 (RC522). Prima (v1.03): solo lettore PN532. Ora: anche RC522 (componente `rc522_nfc`, schede `*_rc522.yaml`), `bambu_tag.h` spostato in `components/nfc/`, `common.yaml` diviso in base + varianti. Perché: richiesta dell'utente di usare un RC522. Le sezioni 1-20 e la cronologia seguente sono quelle della v1.03, riportate per intero.
- 2026-11-28 19:35 — v1.03: aggiunte le sezioni 19-20 (compilazione S3). Prima (v1.02): compilata solo la S2. Ora: compilate anche lolin_s3_mini e esp32-s3-devkitc-1. Perché: richiesta dell'utente. Le sezioni 1-18 e la cronologia seguente sono quelle della v1.02, riportate per intero.
- 2026-11-28 19:10 — v1.02: aggiunte le sezioni 17-18 (scelta slot BMCU). Prima (v1.01): il firmware inviava sempre alla bobina esterna 255/254. Ora: select "Target Slot" con bobina esterna o slot 1-4 (0/0-3). Perché: richiesta dell'utente per usare la BMCU. Le sezioni 1-16 e la cronologia seguente sono quelle della v1.01, riportate per intero.
- 2026-11-28 18:25 — v1.01: aggiunte le sezioni 13-16 (lavoro svolto, decisioni, punti aperti aggiornati, trappole). Prima: v1.00 = ricerca conclusa, nessun codice. Ora: lettura Bambu implementata, compilata e provata su PC con vettori noti; confermate dal codice m0h31h31 la mappatura chiavi, il salt, il diametro float32/64 e il material ID nel blocco 1. Perché: passaggio dalla ricerca allo sviluppo. Le sezioni 1-12 sono quelle della v1.00, riportate per intero (sono invariati i punti 10.1, 10.5 e 10.6; il 10.2 e il 10.4 sono superati dai §13 e §15; il 10.3 è chiuso dal §13).
- 2026-11-28 18:15 — v1.00: creazione del file. Prima: nessun documento. Ora: contesto utente, stato di OpenSpool, layout tag Bambu, derivazione chiavi, piano in 7 passi, codice Python di verifica, punti aperti. Perché: passare il lavoro a una sessione di codice.
