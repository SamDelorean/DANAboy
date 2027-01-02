# DANAboy


**Version 0.1.1 (2027-01-01).** Game Boy (DMG) emulator for the AlphaSmart Dana, built on the [gb6](https://github.com/mlaux/gb6) core (Game Boy -> 68000 JIT): ROM loaded from the SD card, 4 shades of gray, keyboard and touch input, sound through PWM1. **Tested only in the `dana-diag` emulator; not yet on a physical Dana.** To pick up development: [docs/HANDOFF.md](docs/HANDOFF.md).

## Quick start
> **Back up your Dana first.** DANAboy uses the memory where Palm OS keeps your documents and erases them (the EmuTOS notes for the Dana give the same warning). Copy everything you want to keep to a computer.

Full instructions: user manual, [in English](https://samuelcorona.ing/manuales/DANAboy-0.1.1-manual-en.pdf) and [in Spanish](https://samuelcorona.ing/manuales/DANAboy-0.1.1-manual-es.pdf) (PDF). Its source is in [docs/manual](docs/manual/README.md).

1. Download `DANABOY_v0.1.1.img.xz` from the [releases page](https://github.com/SamDelorean/DANAboy/releases), decompress it (`xz -d`) and write it to an SD card (64 MiB, FAT16). It holds DANAboy (`/KERNEL.IMG`) and DanaRun, the program that starts it from Palm OS.
   - Or, on your own FAT card: copy `danaboy-v0.1.1.bin` as `/KERNEL.IMG`, and `danarun.prc` (in `danarun-with-source.zip`) to `/PALM/LAUNCHER/`.
2. Copy **your own** `.gb` ROM to the root of the card (or of the card in the other slot). The first `.GB` file found is loaded (8.3 name). No ROM is distributed.
3. On the Dana, open DanaRun from the Palm OS launcher. DANAboy starts and runs the game; to quit, reset the Dana.

Checked in `dana-diag`: cpu_instrs and dmg-acid2 (free test ROMs) and a 512 KB commercial game, at 20 to 46 FPS depending on the game, with sound.

A native program that boots like EmuTOS (through DanaRun) and only opens `.gb` ROMs. No way back to Palm OS and no extra features.

Independent project: not part of DANA-emu or Dana-OS3K; `dana-diag` is used only as a test platform.

![Mockup](docs/danaboy_view_3x.png)

LCD 560x160, 4 grays. Coordinates in pixels (x, y, width x height).

| Area | Position | Content |
| --- | --- | --- |
| Left | x 0–199 | Original "Danaboy" title; touch D-pad below, 96x96 at (52, 54), 30 px arms |
| Center | (200, 8) 160x144 | Game Boy screen 1:1 |
| Right, top | (398, 7) 124x68 | ROM artwork |
| Right, bottom | B center (428, 124); A center (494, 108); diameter 52 | Touch buttons |

The D-pad and the A/B buttons respond to both touch and keyboard.

## Keyboard
MAME's Game Boy layout, plus an alternative; both work at the same time.

| Game Boy | MAME / Dana | Alternative |
| --- | --- | --- |
| D-pad | Arrow keys | |
| A | Left Alt | X |
| B | Left Ctrl | Z |
| Start | 1 | Enter |
| Select | 5 | Right Shift |

The resistive touch panel reads a single point: direction and button at the same time need the keyboard (or a mix of both).

## Emulator
- Core: gb6, unmodified, in [`third_party/gb6`](third_party/gb6/README.DANABOY.md). DANAboy provides the main loop, LCD, keyboard, SD card and sound (`src/main.c`, `src/gb_port.c`, `src/gb_glue.S`, `src/sdcard.c`, `src/sound.c`).
- Build: `make` (needs `gcc-m68k-linux-gnu`). Produces `build/danaboy.bin`; copy it as `/KERNEL.IMG` onto the DanaRun card.
- ROM: the first `.GB` in the root directory of either card (FAT16/FAT32, 8.3 name). No 256 KB limit; currently up to ~700 KB fits.
- Optional: `make ROM=game.gb` appends a small ROM to the end of `kernel.img` (`tools/pack_rom.py`, 256 KB total at most).
- Original Game Boy (DMG) only, no save files. `FRAME_SKIP=1` (default) draws every other frame; `SOUND=0` disables sound.
- In `dana-diag`: `LUA=danaboy_gb.lua SD2=card_with_rom.img tools/diag/run-danaboy-diag.sh ../DANA-emu out`. Statistics (FPS measured in emulated time, sound samples) end up in `danarun.txt`.

## First test: screen and controls
![Test](docs/controls_test_2x.png)

Standalone program (`kernel.img` for DanaRun) that draws the screen in 4 grays and highlights each control when pressed, by keyboard or touch. In the center: the 4 grays, a block moved by the D-pad (Start centers it; A or B turn it gray), the pen X/Y reading and SEL/START/B/A indicators.

- Build: `make controls-test`. Produces `build/kernel_test.img`.
- DanaRun-ready SD card: `make sd KERNEL=build/kernel_test.img DANA_EMU=path/to/DANA-emu` creates `build/DANABOY.img` (64 MiB, FAT16, with `/KERNEL.IMG` and `/PALM/LAUNCHER/DANARUN.PRC`).
- In `dana-diag`: `make sd KERNEL=build/kernel_test.img DANA_EMU=../DANA-emu`, then `tools/diag/run-danaboy-diag.sh ../DANA-emu out [--window]`. It boots Palm OS, taps DanaRun, presses every control and saves 2 bpp PNG screenshots.
- Desktop simulator without hardware: `make preview` (screenshots in `build/preview/`).
- Regenerate the screen: `make assets` (Pillow, DejaVu); `LOGO=path.png` pastes in the final title art.
- LCD, keyboard and touch code adapted from EmuTOS (GPLv2+). DANAboy is distributed under GPLv3 ([COPYING](COPYING)).

The center image and the artwork are placeholders. Regenerate with `cd docs && python3 mockup.py` (Pillow, DejaVu fonts).

## Credits and licenses
- DANAboy: GPLv3 ([COPYING](COPYING)).
- [gb6](https://github.com/mlaux/gb6), the Game Boy core: GPLv3, unmodified ([details](third_party/gb6/README.DANABOY.md)).
- [DanaRun](https://github.com/davidgiven/emutos/tree/dana/tools/danarun), the Palm OS launcher: Copyright (C) 2021 **David Given**, GPLv2 or later. Redistributed unmodified, with its source and license ([details](third_party/danarun/README.md)).
- LCD, keyboard, touch and SD card code adapted from [EmuTOS](https://github.com/emutos/emutos): GPLv2 or later.

None of these authors is affiliated with DANAboy. Game Boy is a trademark of Nintendo; DANAboy is not affiliated with Nintendo and includes no ROMs.
