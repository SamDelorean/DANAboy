#!/usr/bin/env python3
"""Builds kernel.img for DanaRun: DANAboy program + Game Boy ROM.

Usage: tools/pack_rom.py build/danaboy.bin game.gb build/kernel.img

Format: program, "GBRM", ROM length (32-bit big-endian), ROM.
start.S copies the ROM to ROM_ADDR. DanaRun loads 256 KB at most.
The ROM is never committed to the repository.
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
        sys.exit("the program size is not a multiple of 4")
    if len(rom) < 0x150:
        sys.exit("the ROM is too short")
    img = code + b"GBRM" + struct.pack(">I", len(rom)) + rom
    if len(img) > LIMIT:
        sys.exit("kernel.img would take %d bytes: DanaRun loads at most %d "
                 "(ROM of %d bytes)" % (len(img), LIMIT, len(rom)))
    open(sys.argv[3], "wb").write(img)
    print("%s: %d bytes (program %d + ROM %d)" % (sys.argv[3], len(img), len(code), len(rom)))


if __name__ == "__main__":
    main()
