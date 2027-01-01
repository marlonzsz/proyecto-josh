#!/usr/bin/env bash
# Trae, en revisiones fijas, las piezas de otros proyectos que usa la compilacion. No se guardan en este repositorio.
set -euo pipefail
cd "$(dirname "$0")"
REF=a8905ba1997530ea9afb871ed999435580ea80a1   # mouseos/UniXNU-a04br3
PAN=279cf9bd8e8b1751dcf991f46176dcc0c63d325d   # mouseos/GopFramebuffer, pantalla
CPU=3e46911033f3624b53437a3caab7b88455d71091   # mouseos/ArmCpu, con GICv2
mkdir -p scripts drivers
tmp=$(mktemp -d)
trae() { git init -q "$2"; git -C "$2" fetch -q --depth 1 "https://github.com/$1" "$3"; git -C "$2" checkout -q FETCH_HEAD; }
trae mouseos/UniXNU-a04br3 "$tmp/ref" "$REF"
for f in build-arm-driver.py a04br3_runtime_config.py a04br3_busy_control_config.py build-platform-power.py; do cp "$tmp/ref/scripts/$f" scripts/; done
cp "$tmp/ref/package/ShengPlatformPower.cpp" package/   # licencia MIT
sed -e 's#kits/a04br3#kits/k10#; s#build/a04br3-root-key#build/k10-root-key#g; s#libA04BR3RootKey#libK10RootKey#g' "$tmp/ref/scripts/build-a04br3-root-key.py" > scripts/build-k10-root-key.py
cp "$tmp/ref/package/KeyStoreProbe.cpp" package/   # BSD-2-Clause-Patent
cp herramientas/build-k10-board.py scripts/
cp "$tmp/ref/package/"{LegacyDisplayProbe,HidInputProbe,TouchState}.cpp package/   # BSD-2-Clause-Patent
sed -e "s#kits/a04br3#kits/k10#; s#build/a04br3-board/libA04BR3Board.a#build/k10-board/libK10Board.a#; s#build-a04br3-legacy-display.py#build-k10-legacy-display.py#g" \
    -e "/^input_source=KIT/d" -e "s#hid_obj,touch_obj,input_obj,#hid_obj,touch_obj,#" "$tmp/ref/scripts/build-a04br3-legacy-display.py" > scripts/build-k10-legacy-display.py
cp "$tmp/ref/package/A04BR3RootProbe.c" package/   # BSD-2-Clause-Patent
[ -d drivers/ArmCpu ] || { mkdir -p drivers; trae mouseos/ArmCpu drivers/ArmCpu "$CPU"; }
[ -d drivers/NativeMobileDisplay ] || { trae mouseos/GopFramebuffer drivers/NativeMobileDisplay "$PAN"; python3 herramientas/parche-pantalla.py drivers/NativeMobileDisplay/NativeLegacyDisplay.cpp; }
echo "piezas listas"
