# DanaRun inside DANAboy

**DanaRun** is the Palm OS program that loads `/KERNEL.IMG` from the SD card and
starts it. It was written by **David Given** as part of his EmuTOS port to the
AlphaSmart Dana. It is not DANAboy's work; DANAboy only redistributes it.

- Copyright (C) 2021 David Given.
- License: GNU General Public License, version 2 or (at your option) any later
  version. Full text in `COPYING`. It comes with no warranty.
- Origin: [davidgiven/emutos](https://github.com/davidgiven/emutos/tree/dana/tools/danarun),
  branch `dana`, commit `9c42ef0f2c2fa9d1e217fced9da68901b2326e8b`, `tools/danarun/`.

All files are unmodified copies:

| File | Content |
| --- | --- |
| `danarun.prc` | The program, as built and published by its author (not rebuilt here). SHA-256 `3ad7c8eb4460c2f9603583b66e2dd7b137c033421da3b5f598988391abcd12ce` |
| `danarun.c`, `palmboot.S`, `Makefile` | Its complete source. To rebuild, use them inside the EmuTOS tree with prc-tools and the m68k-atari-mint binutils |
| `COPYING` | GPL version 2 (`doc/license.txt` in EmuTOS) |

The author published this `danarun.prc` in commit `f386b4ca`; the later changes to
the source only touch whitespace and editor comments.

David Given and the EmuTOS project are not affiliated with DANAboy and do not
endorse it. Please report DANAboy problems to DANAboy, not to them.
