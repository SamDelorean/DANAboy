#!/usr/bin/env bash
# Lanza DANAboy (main + binarios) en dana-diag CON ventana en :0, sin limite de tiempo.
set -euo pipefail
cd /home/spc/projects/dana/DANAboy
ROM="${1:-roms/privadas/GAME.GB}"
git fetch -q origin main binarios
git checkout -q -B main origin/main
mkdir -p build
git show origin/binarios:danaboy.bin > build/danaboy.bin
cp build/danaboy.bin build/kernel.img
make -o build/kernel.img -o build/danaboy.bin sd DANA_EMU=../DANA-emu
python3 -I ../DANA-emu/tools/make_dana_boot_sd.py build/ROMS.img ROMS "$ROM=/GAME.GB"
EMU=/home/spc/projects/dana/DANA-emu
OUT="salida/ventana_$(date +%Y%m%d_%H%M)"; mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd -P)"
cp build/DANABOY.img "$OUT/DANABOY.img"; cp build/ROMS.img "$OUT/SD2.img"
export DISPLAY=:0 XAUTHORITY=/home/spc/.Xauthority DANA_REPO_ROOT="$EMU" DANA_LCD_DUMP_DIR="$OUT" DANABOY_FRAMES=100000000
exec "$EMU/tools/run-palm-uk15.sh" -window -skip_gameinfo -nowriteconfig \
  -sd1 "$OUT/DANABOY.img" -sd2 "$OUT/SD2.img" \
  -autoboot_script "$PWD/tools/diag/danaboy_gb.lua" -autoboot_delay 0 >"$OUT/run.log" 2>&1
