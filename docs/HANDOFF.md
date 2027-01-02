# Handoff — 2027-01-01

## Released version: v0.1.0 (first release, 2026-12-05)
- Everything is on `main`; the old work branches (`prueba-pantalla-controles`, `emulador-gb6`) are fully merged and can be deleted. `binarios` only holds a prebuilt `danaboy.bin` for test machines without an m68k compiler.
- Tag `v0.1.0` on `main`, GitHub release with `danaboy-v0.1.0.bin` (= `/KERNEL.IMG`), `DANABOY_v0.1.0.img.xz` (SD card with `/KERNEL.IMG` only) and `SHA256SUMS`. Only our own files are released: no ROMs, no copyrighted artwork and no third-party binaries; users get DanaRun from [its source](https://github.com/davidgiven/emutos/tree/dana/tools/danarun).
- Tested only in `dana-diag`; a physical Dana is still missing.
- New version: clean `make` on `main` (the binary is reproducible, compare sha256), an SD image with only `/KERNEL.IMG` (`python3 -I DANA-emu/tools/make_dana_boot_sd.py DANABOY.img DANABOY build/danaboy.bin=/KERNEL.IMG`), `xz -9`, tag `vX.Y.Z` and a release with those files and their sha256.

## v0.1.1 (2027-01-01): DanaRun included
- Same `danaboy.bin` as v0.1.0. The SD image now also carries DanaRun, so the card boots as downloaded (only the user's ROM is missing). This replaces the v0.1.0 rule of shipping only our own files: DanaRun is GPLv2 or later, so it can be redistributed with its license, source and credit, all in `third_party/danarun` and on the card itself. Still no ROMs and no copyrighted artwork.
- Release files: `make release VERSION=X.Y.Z DANA_EMU=path/to/DANA-emu` writes them to `build/release`. Tag `vX.Y.Z` on `main` after merging, so the tag holds the source of everything shipped.

## User manual (2027-01-01)
- PDF in English and Spanish on [samuelcorona.ing](https://samuelcorona.ing/en/danaboy-game-boy-en-la-dana.html). The English chapters, the look and the build script are in [docs/manual](manual/README.md); what is still unchecked is in [docs/manual/STATUS.md](manual/STATUS.md).
- Running DANAboy overwrites memory below 4 MiB, where Palm OS keeps its documents: users must back up first.

## Open items after v0.1.0
- Test on a physical Dana: boot through DanaRun, keyboard, pen calibration (provisional values from `dana-diag`), sound level and real FPS.
- Final title logo: the "Danaboy" text on the left is provisional; `make assets LOGO=logo.png` pastes a 4-gray PNG into its slot (about 180x40 px).
- Save files (`.sav`): not supported (needs writing to the SD card).
- ROM artwork box and a ROM picker: not done (the first `.GB` on the card is loaded).
- Game Boy Color: not supported (DMG only).

## Scope (decided)
- Independent project: Game Boy emulator for the AlphaSmart Dana, proof of concept.
- Boots like EmuTOS (Palm OS -> DanaRun -> takeover). Only opens `.gb` ROMs.
- No way back to Palm OS and no extra features.
- Screen: see the [README](../README.md). 1:1 image in the center; "Danaboy" and touch D-pad on the left; artwork and A/B buttons on the right. D-pad and A/B via touch and keyboard.

## Waiting for the owner's confirmation
- Keyboard (shipped as is in v0.1.0): MAME layout (arrows, Left Alt = A, Left Ctrl = B, 1 = Start, 5 = Select) plus the X/Z/Enter/Right Shift alternative. See the [README](../README.md).
- First test (2026-12-04): screen, keyboard and pen checked in `dana-diag` (branch `prueba-pantalla-controles`).
- Sound: in scope (decided 2026-12-04, see below).

## How it boots (from the DanaRun code, davidgiven/emutos branch `dana`, tools/danarun)
- Loads `/kernel.img` from the card through Palm VFS in 32 KB blocks; because of its table size, 256 KB at most.
- `palmboot.S` gathers the blocks at an **arbitrary** address and enters byte 0 through TRAP #0 (supervisor mode, interrupts off): the binary must be position independent or relocate itself.
- After that there is no Palm OS: screen, keyboard, touch and SD/FAT are our own. EmuTOS's Dana code is the reference (GPL; reusing it sets the license).
- ROM artwork and a ROM list need the program to read the SD card (or a modified DanaRun that preloads them; not decided).

## Game Boy core (decided 2026-12-04)
- Reuses [gb6](https://github.com/mlaux/gb6) (GPLv3): C core (`src/`), Game Boy -> 68k JIT translator (`compiler/`, already supports the 68000) and a Mac frontend in `system6/`, replaced by our own screen, keyboard, touch and SD code.
- Accepted consequence: DANAboy is published under GPLv3 (proof of concept for the next phase).
- Sound: gb6's APU generates samples at ~11 kHz; output through the VZ's PWM1 (mono, 5-byte FIFO; see DANA-emu `docs/H5_PWM_POWER_INTEGRATION_20261115.md`).
- 4 grays: the LCD's hardware 2 bpp mode.
- Memory: 8/16 MiB SDRAM (EmuTOS uses only 4 MiB); gb6 needs 2-8 MB depending on the game. `kernel.img` 256 KB max; the `.gb` ROM is read from the SD card.
- Fallback: Phoinix (GPLv2+, Palm OS, no sound). Unlicensed reference: gb68k (TI-89). Rejected: Liberty (closed), uGB (no permission), Peanut-GB (slow on the 68000).
- First step after the screen and controls test: build the core for the Dana and measure FPS in `dana-diag`. Done (branch `emulador-gb6`, see below).

## Emulator (branch `emulador-gb6`, 2026-12-05)
- gb6 commit `a958ed2` copied **unmodified** into `third_party/gb6` (`src/`, `compiler/` and, from `system6/`, only `jit.c`, `cache.c`, `dispatcher_asm.c`, `lcd_render_bg.s`). The Mac frontend parts are provided by DANAboy: `src/main.c` (loop, LCD, buttons, FPS), `src/gb_port.c` + `src/port/*.h` (minimal libc, JIT arena, clock, settings), `src/gb_glue.S`, `src/sdcard.c`, `src/sound.c`.
- Pitfalls found while porting (don't touch without knowing them):
  - m68k-linux GCC 13 generates `movew` to odd addresses (address error on the 68000): hence `-mstrict-align -fno-store-merging -fno-expensive-optimizations`.
  - gb6 was built with Retro68, which passes `u16`/`u8` in 2 bytes; Linux GCC uses 4. JIT code calls C through the bridges in `src/gb_glue.S`.
  - `dmg.rom_bank_switch_hook` must be set (`system6/emulator.c` did it); without it the JIT runs code from the wrong bank.
- Memory (all below 4 MiB, like EmuTOS): program at 0x2140, stack below 1 MiB, JIT arena 1–3 MiB, heap, ROM at 0x340000 (~700 KB max). Own exception handlers (`start.S`): report over UART1.
- ROM: first `.GB` in the root of card 0 (CS PJ3) or card 1 (CS PF2), over SPI1 like EmuTOS. In `dana-diag`, card 0 is `-sd1` (DanaRun's card) and card 1 is `-sd2`. Optional: ROM appended to `kernel.img` (`tools/pack_rom.py`).
- Sound: gb6 APU at 11 kHz, 2 KB ring buffer and the PWM1 interrupt (level 6, vector 70). SYSCLK measured in `dana-diag`: 33.16 MHz; PWM1 at 11,142 samples/s.
- Measurements in `dana-diag` (Game Boy FPS in emulated time, `FRAME_SKIP=1`): cpu_instrs 20–29 (≈3 in its stress section, which is slow in gb6 too); dmg-acid2 26–28 with sound; a 512 KB commercial game loaded from the SD card (not included): 35–46 FPS on the title screen and menu, with sound. The key fix was `rom_bank_switch_hook` (without it the JIT always used bank 1 and hung on a gray screen).
- Test: `LUA=danaboy_gb.lua SD2=... tools/diag/run-danaboy-diag.sh`; statistics at 0x1f00 (`src/gb_port.h`) and over UART1 in `danarun.txt`. ROM-less binary for test machines without an m68k compiler: branch `binarios`.
- Pending: see "Open items after v0.1.0" above.

## First test: how it is built
- `src/start.S`: copies the image to 0x2140 (like EmuTOS) with a routine at 0x1000, clears BSS, stack at 1 MiB.
- `src/dana_hw.c`: 2 bpp LCD (`LPICF`=0x09, `LVPW`=70, `LGPMR`=0xA4: grays 1/3 and 2/3), keyboard controller over SPI2 (EmuTOS protocol), pen over SPI2 with a fixed calibration taken from dana-diag's `pen_exchange` (X 290+3470, Y 200+3450). No interrupts: polled every ~16.7 ms.
- `src/app.c`: mapping and drawing, no hardware; `tools/preview.c` runs it on a PC.
- `src/assets.h`: generated by `tools/genassets.py` (idle and pressed screens).
- What to check in `dana-diag`: the screen appears with 4 distinct grays, each control highlights, the pen gives consistent X/Y. If the keyboard doesn't respond, it's the same open risk as in EmuTOS.

## Test platform
- `dana-diag` from [DANA-emu](https://github.com/SamDelorean/DANA-emu); a single executable, no variants.
- Reference campaign: `tools/run-danarun-boot.sh` (builds two SD cards, walks Palm OS, launches DanaRun, captures PNGs). Report: `docs/DANA_EMUTOS_SD_BOOT_20261204.md`.
- No physical Dana yet.

## Open risks
- In EmuTOS the keyboard didn't respond to Ctrl+Z + `ls`; cause not investigated.
- Single-point resistive touch: can't do D-pad and a button at once.
- m68k compiler: install it with `apt install gcc-m68k-linux-gnu`.
- Performance measured only in `dana-diag`; a physical Dana is still missing.

## Rules
- Public repo, in English: never commit ROMs (commercial Game Boy, Palm OS or private images) or copyrighted artwork.
- Background: entry FUT-DANA-GB (2026-10-30) in the Dana-OS3K master plan; this scope replaces it where they differ (no `.sav`).
