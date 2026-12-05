#!/usr/bin/env python3
"""Arma kernel.img para DanaRun: programa DANAboy + ROM Game Boy.

Uso: tools/pack_rom.py build/danaboy.bin juego.gb build/kernel.img

Formato: programa, "GBRM", longitud de la ROM (32 bits big-endian), ROM.
start.S copia la ROM a ROM_ADDR. DanaRun no carga mas de 256 KB.
La ROM nunca se sube al repositorio.
"""
import struct
import sys

LIMIT = 256 * 1024


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    code = open(sys.argv[1], "rb").read()
    rom = open(sys.argv[2], "rb").read()
    if len(code) % 4:
        sys.exit("el programa no termina en multiplo de 4")
    if len(rom) < 0x150:
        sys.exit("la ROM es demasiado corta")
    img = code + b"GBRM" + struct.pack(">I", len(rom)) + rom
    if len(img) > LIMIT:
        sys.exit("kernel.img ocuparia %d bytes: DanaRun carga como maximo %d "
                 "(ROM de %d bytes)" % (len(img), LIMIT, len(rom)))
    open(sys.argv[3], "wb").write(img)
    print("%s: %d bytes (programa %d + ROM %d)" % (sys.argv[3], len(img), len(code), len(rom)))


if __name__ == "__main__":
    main()
