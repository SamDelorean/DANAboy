#!/usr/bin/env bash
# Corre la prueba de DANAboy en dana-diag: Palm OS UK1.5 -> DanaRun -> DANAboy.
# Uso: tools/diag/run-danaboy-diag.sh RUTA_DANA_EMU SALIDA [--ventana]
#   Necesita build/DANABOY.img (make sd) y la ROM privada que usa
#   tools/run-palm-uk15.sh de DANA-emu. Deja capturas PNG en SALIDA/out_*.
#   --ventana: muestra la emulacion en pantalla (por defecto, sin video).
#   LUA=danaboy_gb.lua: guion del emulador (por defecto, la prueba de controles).
#   SD2=imagen.img: segunda tarjeta (ranura de EmuTOS/SPI1), p. ej. con la ROM .GB.
set -euo pipefail
HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
REPO="$(cd -- "$HERE/../.." && pwd -P)"
EMU="$(cd -- "$1" && pwd -P)"
W="$(mkdir -p "$2" && cd "$2" && pwd -P)"
VIDEO=(-video none -sound none -nothrottle)
[[ "${3:-}" == "--ventana" ]] && VIDEO=()
IMG="$REPO/build/DANABOY.img"
[[ -s "$IMG" ]] || { echo "Falta $IMG: ejecuta 'make sd DANA_EMU=$EMU'" >&2; exit 1; }
OUT="$W/out_$(date +%Y%m%d_%H%M)"; mkdir -p "$OUT"
cp -- "$IMG" "$OUT/DANABOY.img"      # copia: la emulacion puede escribir en la tarjeta
SD2ARGS=()
if [[ -n "${SD2:-}" ]]; then cp -- "$SD2" "$OUT/SD2.img"; SD2ARGS=(-sd2 "$OUT/SD2.img"); fi
export DANA_REPO_ROOT="$EMU" DANA_LCD_DUMP_DIR="$OUT" SDL_AUDIODRIVER=dummy
[[ ${#VIDEO[@]} -gt 0 ]] && export SDL_VIDEODRIVER=dummy
rc=0
timeout 1500 "$EMU/tools/run-palm-uk15.sh" "${VIDEO[@]}" -skip_gameinfo -nowriteconfig -log \
  -sd1 "$OUT/DANABOY.img" "${SD2ARGS[@]}" \
  -autoboot_script "$HERE/${LUA:-danaboy_boot.lua}" -autoboot_delay 0 >"$OUT/run.log" 2>&1 || rc=$?
echo "rc=$rc" >>"$OUT/run.log"
python3 -I - "$OUT" <<'PY'
import glob, struct, sys, zlib
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
for f in sorted(glob.glob(sys.argv[1] + "/f_*.bin")):
    b = open(f, "rb").read()
    if "categoria" in f:   # Palm OS: 1 bpp, 70 bytes por linea
        depth, stride = 1, 70
    else:                  # DANAboy: 2 bpp, 140 bytes por linea
        depth, stride = 2, 140
    raw = b"".join(b"\0" + bytes(255 ^ c for c in b[y*stride:(y+1)*stride]) for y in range(160))
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 560, 160, depth, 0, 0, 0, 0))
    open(f[:-3] + "png", "wb").write(png + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))
PY
grep -E "DANARUN_TAPPED|LPICF|END|NO_|STATS|UART" "$OUT/danarun.txt" || true
echo "LISTO $OUT rc=$rc"
