#!/usr/bin/env bash
# Corrida del emulador gb6 en dana-diag. Uso: salida/gb_run.sh ROM [cuadros]
set -euo pipefail
cd /home/spc/projects/dana/DANAboy
git fetch -q origin emulador-gb6 binarios
git checkout -q emulador-gb6 && git merge -q --ff-only origin/emulador-gb6
mkdir -p build roms
git show origin/binarios:danaboy.bin > build/danaboy.bin
sha256sum build/danaboy.bin
[ -s roms/cpu_instrs.gb ] || curl -fsSL -o roms/cpu_instrs.gb https://raw.githubusercontent.com/retrio/gb-test-roms/master/cpu_instrs/cpu_instrs.gb
[ -s roms/dmg-acid2.gb ] || curl -fsSL -o roms/dmg-acid2.gb https://github.com/mattcurrie/dmg-acid2/releases/download/v1.0/dmg-acid2.gb
python3 -I tools/pack_rom.py build/danaboy.bin "$1" build/kernel.img
make KERNEL=build/kernel.img -o build/kernel.img -o build/danaboy.bin sd DANA_EMU=../DANA-emu
export DANABOY_FRAMES="${2:-3600}"
LUA=danaboy_gb.lua tools/diag/run-danaboy-diag.sh ../DANA-emu salida
