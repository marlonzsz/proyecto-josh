#!/usr/bin/env bash
# Trae, en revisiones fijas, las piezas de otros proyectos que usa la compilacion. No se guardan en este repositorio.
set -euo pipefail
cd "$(dirname "$0")"
REF=a8905ba1997530ea9afb871ed999435580ea80a1   # mouseos/UniXNU-a04br3
CPU=3e46911033f3624b53437a3caab7b88455d71091   # mouseos/ArmCpu, con GICv2
mkdir -p scripts drivers
tmp=$(mktemp -d)
trae() { git init -q "$2"; git -C "$2" fetch -q --depth 1 "https://github.com/$1" "$3"; git -C "$2" checkout -q FETCH_HEAD; }
trae mouseos/UniXNU-a04br3 "$tmp/ref" "$REF"
for f in build-arm-driver.py a04br3_runtime_config.py a04br3_busy_control_config.py build-platform-power.py; do cp "$tmp/ref/scripts/$f" scripts/; done
cp "$tmp/ref/package/ShengPlatformPower.cpp" package/   # licencia MIT
[ -d drivers/ArmCpu ] || { mkdir -p drivers; trae mouseos/ArmCpu drivers/ArmCpu "$CPU"; }
echo "piezas listas"
