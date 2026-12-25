#!/usr/bin/env bash
# Corrida con la ROM en la segunda tarjeta (ranura SPI1). Uso: salida/gb_run_sd.sh ROM.GB [cuadros]
set -euo pipefail
cd /home/spc/projects/dana/DANAboy
BR="${BR:-main}"; git fetch -q origin "$BR" binarios
git checkout -q -B "$BR" "origin/$BR"
mkdir -p build
git show origin/binarios:danaboy.bin > build/danaboy.bin
sha256sum build/danaboy.bin
cp build/danaboy.bin build/kernel.img
make -o build/kernel.img -o build/danaboy.bin sd DANA_EMU=../DANA-emu
python3 -I ../DANA-emu/tools/make_dana_boot_sd.py build/ROMS.img ROMS "$1=/GAME.GB"
export DANABOY_FRAMES="${2:-3600}" SD2=build/ROMS.img
LUA=danaboy_gb.lua tools/diag/run-danaboy-diag.sh ../DANA-emu salida
