# CLAUDE.md — OpenSpool (fork chicco83) con lettura tag Bambu Lab
Versione: v1.18 — 2026-12-04 01:01 (Europe/Rome)

## Regole di lavoro (obbligatorie)
1. **Versioning**: ogni codice o manuale creato/modificato porta versione, data e ora in cima al contenuto (e nel nome del file per i documenti). Se correggi una parte di codice, lascia la versione precedente come commento con la data.
2. **Tre documenti sempre aggiornati**: `CONTEXT_OPENSPOOL_BAMBU_vX_YY_<data>_<ora>.md` (nuova versione = precedente copiata per intero + novità; ultimo: v1.18), `CHANGELOG.md` (diario cumulativo, voci datate in cima, con prima/dopo e misure), `MANUAL.md` (parte corrente in alto + sezione "Storico modifiche" in fondo). Ogni file è autosufficiente: niente "vedi vX" o "invariato".
3. **Verificare prima di scrivere "fatto"**: query, file, output di comando. Cosa scritto ma non provato va dichiarato come non provato. Provato su hardware reale (2026-12-03, log dell'utente): lettura di un tag Bambu vero con RC522 + S2 mini. NON ancora provato: invio MQTT/A1+BMCU, PN532, tag NTAG OpenSpool, rimozione tag, log con l'IP assegnato dal router di casa (l'utente dichiara che il Wi-Fi funziona dopo il riavvio del router); verificata l'associazione a un hotspot del telefono con ESPHome 2026.11.2.
4. **Git con più sessioni**: `git pull --rebase`; commit solo dei file modificati, aggiunti per nome (mai `git add -A`/`.`); messaggio descrittivo; push subito su `main`; poi verifica che la copia locale coincida col commit. Conflitti su .md: tenere entrambe le modifiche.
5. Mai credenziali/segreti (codice LAN Bambu, password Wi-Fi) nei documenti o nel repo.
6. Se una richiesta di cancellare/annullare codice è ambigua, chiedere cosa va tolto prima di farlo (errore del 2026-12-04: porting tolto per equivoco).
7. Fine di ogni ciclo: elencare i punti aperti successivi, o dire che non ce ne sono e che la sessione si può archiviare.

## Ambito (decisione dell'utente del 2026-12-04)
Il fork supporta, compila e testa solo `firmware/lolin_s2_mini_rc522.yaml` (RC522 + Lolin S2 mini, ESPHome 2026.11.2). Le varianti PN532, S3 mini RC522 e DevKitC restano nel repo, non mantenute e non ricompilate dopo il porting. Non cancellarle senza una richiesta esplicita.

## Mappa del progetto
- `firmware/` ESPHome: `common.yaml`, `conf.d/`, `bambu.h` (payload MQTT), `components/pn532`, `components/rc522_nfc` e `components/nfc` (locali; `nfc/bambu_tag.h` decodifica i tag Bambu per entrambi i lettori), `common_base.yaml` + `common.yaml` (PN532) / `common_rc522.yaml` (RC522), `test/` (test su PC).
- Compilare con ESPHome **2026.11.2** (porting del 2026-12-03, scelta dell'utente; compila anche con la 2025.8.1 del progetto originale, verificato prima dell'identità del fork) in Python 3.12; cambiando versione cancellare `firmware/.esphome/build/openspool`: `cd firmware && esphome compile lolin_s2_mini_rc522.yaml`.
- Test su PC: `sh firmware/test/run_host_test.sh`.
- **Branch: si lavora solo su `main`** (decisione dell'utente del 2026-12-03; prima si usava il ramo `ccr-45e183f0-11ftg7`, ora fermo a `4cf0f72` e non più usato). Commit e push direttamente su `main`.
