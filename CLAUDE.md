# CLAUDE.md — OpenSpool (fork chicco83) con lettura tag Bambu Lab
Versione: v1.03 — 2026-11-28 19:35 (Europe/Rome)

## Regole di lavoro (obbligatorie)
1. **Versioning**: ogni codice o manuale creato/modificato porta versione, data e ora in cima al contenuto (e nel nome del file per i documenti). Se correggi una parte di codice, lascia la versione precedente come commento con la data.
2. **Tre documenti sempre aggiornati**: `CONTEXT_OPENSPOOL_BAMBU_vX_YY_<data>_<ora>.md` (nuova versione = precedente copiata per intero + novità; ultimo: v1.03), `CHANGELOG.md` (diario cumulativo, voci datate in cima, con prima/dopo e misure), `MANUAL.md` (parte corrente in alto + sezione "Storico modifiche" in fondo). Ogni file è autosufficiente: niente "vedi vX" o "invariato".
3. **Verificare prima di scrivere "fatto"**: query, file, output di comando. Cosa scritto ma non provato va dichiarato come non provato. Oggi NON è provato su hardware reale: lettura di un tag Bambu vero, PN532, A1+BMCU.
4. **Git con più sessioni**: `git pull --rebase`; commit solo dei file modificati, aggiunti per nome (mai `git add -A`/`.`); messaggio descrittivo; push subito; poi verifica che la copia locale coincida col commit. Conflitti su .md: tenere entrambe le modifiche.
5. Mai credenziali/segreti (codice LAN Bambu, password Wi-Fi) nei documenti o nel repo.
6. Fine di ogni ciclo: elencare i punti aperti successivi, o dire che non ce ne sono e che la sessione si può archiviare.

## Mappa del progetto
- `firmware/` ESPHome: `common.yaml`, `conf.d/`, `bambu.h` (payload MQTT), `components/pn532` e `components/nfc` (locali, con `bambu_tag.h` per i tag Bambu), `test/` (test su PC).
- Compilare con ESPHome **2025.8.1** (Python 3.12): `cd firmware && esphome compile lolin_s2_mini.yaml`.
- Test su PC: `sh firmware/test/run_host_test.sh`.
- Branch di sviluppo della sessione cloud: `ccr-45e183f0-11ftg7`.
