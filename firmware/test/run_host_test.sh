#!/bin/sh
# run_host_test.sh — v1.00 — 2026-11-28
# Compila ed esegue su PC il test di bambu_tag.h (derivazione chiavi HKDF + parsing blocchi).
# Richiede le sorgenti mbedTLS: di default quelle gia' scaricate da PlatformIO/ESPHome
# dopo una compilazione del firmware (esphome compile lolin_s2_mini.yaml).
# Uso: sh firmware/test/run_host_test.sh [percorso/mbedtls]
set -e
M=${1:-$HOME/.platformio/packages/framework-espidf/components/mbedtls/mbedtls}
D=$(cd "$(dirname "$0")" && pwd)
T=$(mktemp -d)
F="-DMBEDTLS_CONFIG_FILE=\"mbedtls_host_config.h\" -I$D -I$M/include -I$M/library"
for f in hkdf md sha256 platform_util platform constant_time; do gcc -c $F $M/library/$f.c -o $T/$f.o; done
g++ -std=c++14 $F -I$D/../components/pn532 -c $D/bambu_tag_test.cpp -o $T/t.o
g++ $T/t.o $T/hkdf.o $T/md.o $T/sha256.o $T/platform_util.o $T/platform.o $T/constant_time.o -o $T/t
$T/t
