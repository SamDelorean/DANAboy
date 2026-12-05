# Relevo — 2026-12-05

## Versión publicada: v0.1.0 (primera entrega)
- Rama `main`, etiqueta `v0.1.0`, release en GitHub con `danaboy-v0.1.0.bin` (= `/KERNEL.IMG`), `DANABOY_v0.1.0.img.xz` (tarjeta SD lista) y `danarun.prc`. Sin ROM ni artwork con derechos.
- Probado solo en `dana-diag`; falta una Dana física.
- Nueva versión: `make` limpio en `main` (binario reproducible, comparar sha256), `make sd KERNEL=build/danaboy.bin DANA_EMU=...`, `xz -9`, etiqueta `vX.Y.Z` y release con esos archivos y sus sha256.

## Alcance (decidido)
- Proyecto independiente: emulador de Game Boy para AlphaSmart Dana, prueba de concepto.
- Arranca como EmuTOS (Palm OS -> DanaRun -> toma de control). Solo abre ROM `.gb`.
- Sin salida a Palm OS ni funciones extra.
- Pantalla: ver [README](../README.md). Imagen 1:1 al centro; "Danaboy" y cruz táctil a la izquierda; artwork y botones A/B a la derecha. Cruz y A/B por táctil y teclado.

## Pendiente de confirmar por el usuario
- Teclado (usado tal cual en v0.1.0): esquema de MAME (flechas, Alt izq. = A, Ctrl izq. = B, 1 = Start, 5 = Select) más alternativa X/Z/Enter/Shift derecho. Ver [README](../README.md).
- Primera prueba (2026-12-04): pantalla, teclado y lápiz comprobados en `dana-diag` (rama `prueba-pantalla-controles`).
- Sonido: entra en el alcance (decidido 2026-12-04, ver abajo).

## Cómo arranca (del código de DanaRun, davidgiven/emutos rama `dana`, tools/danarun)
- Carga `/kernel.img` desde la tarjeta mediante Palm VFS en bloques de 32 KB; por el tamaño de su tabla, máximo 256 KB.
- `palmboot.S` junta los bloques en una dirección **arbitraria** y entra en el byte 0 por TRAP #0 (supervisor, interrupciones apagadas): el binario debe ser independiente de posición o reubicarse.
- Después no hay Palm OS: pantalla, teclado, táctil y SD/FAT son propios. El código Dana de EmuTOS es referencia (GPL; reutilizarlo condiciona la licencia).
- El artwork y la lista de ROM requieren leer la SD desde el programa (o modificar DanaRun para precargarlos; no decidido).

## Núcleo Game Boy (decidido 2026-12-04)
- Se reutiliza [gb6](https://github.com/mlaux/gb6) (GPLv3): núcleo en C (`src/`), traductor JIT de Game Boy a 68k (`compiler/`, ya contempla el 68000) y frontend Mac en `system6/`, que se sustituye por pantalla, teclado, táctil y SD propios.
- Consecuencia aceptada: DANAboy se publica como GPLv3 (prueba de concepto para la siguiente fase).
- Sonido: el APU de gb6 genera muestras a ~11 kHz; salida por PWM1 de la VZ (mono, FIFO de 5 bytes; ver DANA-emu `docs/H5_PWM_POWER_INTEGRATION_20261115.md`).
- 4 grises: modo de 2 bpp del LCD por hardware.
- Memoria: SDRAM 8/16 MiB (EmuTOS solo usa 4 MiB); gb6 pide 2-8 MB según el juego. `kernel.img` máx. 256 KB; la ROM `.gb` se lee de la SD.
- Respaldo: Phoinix (GPLv2+, Palm OS, sin sonido). Referencia sin licencia: gb68k (TI-89). Descartados: Liberty (cerrado), uGB (sin permiso), Peanut-GB (lento en 68000).
- Primer paso tras la prueba de pantalla y controles: compilar el núcleo para la Dana y medir FPS en `dana-diag`. Hecho (rama `emulador-gb6`, ver abajo).

## Emulador (rama `emulador-gb6`, 2026-12-05)
- gb6 commit `a958ed2` copiado **sin cambios** en `third_party/gb6` (`src/`, `compiler/` y de `system6/` solo `jit.c`, `cache.c`, `dispatcher_asm.c`, `lcd_render_bg.s`). Lo del frontend Mac lo pone DANAboy: `src/main.c` (bucle, LCD, botones, FPS), `src/gb_port.c` + `src/port/*.h` (libc mínima, arena JIT, reloj, ajustes), `src/gb_glue.S`, `src/sdcard.c`, `src/sound.c`.
- Trampas encontradas al portar (no tocar sin saberlo):
  - GCC 13 de m68k-linux genera `movew` a direcciones impares (error de dirección en el 68000): por eso `-mstrict-align -fno-store-merging -fno-expensive-optimizations`.
  - gb6 se compiló con Retro68, que pasa los `u16`/`u8` en 2 bytes; GCC Linux usa 4. El código JIT llama a C a través de los puentes de `src/gb_glue.S`.
  - Hay que fijar `dmg.rom_bank_switch_hook` (lo hacía `system6/emulator.c`); sin él el JIT ejecuta código del banco equivocado.
- Memoria (todo bajo 4 MiB, como EmuTOS): programa en 0x2140, pila bajo 1 MiB, arena JIT 1–3 MiB, montículo, ROM en 0x340000 (máx. ~700 KB). Excepciones propias (`start.S`): informe por UART1.
- ROM: primera `.GB` de la raíz de la tarjeta 0 (CS PJ3) o la 1 (CS PF2), por SPI1 como EmuTOS. En `dana-diag`, la tarjeta 0 es `-sd1` (la de DanaRun) y la 1 es `-sd2`. Opcional: ROM pegada a `kernel.img` (`tools/pack_rom.py`).
- Sonido: APU de gb6 a 11 kHz, anillo de 2 KB y la interrupción de PWM1 (nivel 6, vector 70). SYSCLK medido en `dana-diag`: 33,16 MHz; PWM1 a 11.142 muestras/s.
- Medidas en `dana-diag` (FPS de Game Boy con el tiempo emulado, `FRAME_SKIP=1`): cpu_instrs 20–29 (≈3 en su parte de estrés, que en gb6 también es lenta); dmg-acid2 26–28 con sonido; juego comercial de 512 KB cargado desde la SD (no se incluye): 35–46 FPS en título y menú, con sonido. El arreglo clave fue `rom_bank_switch_hook` (sin él el JIT usaba siempre el banco 1 y se colgaba en gris).
- Prueba: `LUA=danaboy_gb.lua SD2=... tools/diag/run-danaboy-diag.sh`; estadísticas en 0x1f00 (`src/gb_port.h`) y por UART1 en `danarun.txt`. Binario sin ROM para el Vontar (sin compilador m68k): rama `binarios`.
- Pendiente: medir en una Dana física; partidas guardadas (`.sav`) fuera de alcance; artwork de la ROM y lista de ROM; Game Boy Color sin soporte (solo DMG).

## Primera prueba: cómo está hecha
- `src/start.S`: copia la imagen a 0x2140 (como EmuTOS) con una rutina en 0x1000, borra BSS, pila en 1 MiB.
- `src/dana_hw.c`: LCD 2 bpp (`LPICF`=0x09, `LVPW`=70, `LGPMR`=0xA4: grises 1/3 y 2/3), ST por SPI2 (protocolo de EmuTOS), lápiz por SPI2 con calibración fija tomada de `pen_exchange` de dana-diag (X 290+3470, Y 200+3450). Sin interrupciones: sondeo cada ~16,7 ms.
- `src/app.c`: mapeo y dibujo, sin hardware; `tools/preview.c` lo ejecuta en el PC.
- `src/assets.h`: generado por `tools/genassets.py` (pantalla en reposo y pulsada).
- Qué mirar en `dana-diag`: que aparezca la pantalla con 4 grises distintos, que cada control se resalte, que el lápiz dé X/Y coherentes. Si el teclado no responde, es el mismo riesgo abierto que en EmuTOS.

## Plataforma de prueba
- `dana-diag` de [DANA-emu](https://github.com/SamDelorean/DANA-emu); un solo ejecutable, sin variantes.
- Campaña de referencia: `tools/run-danarun-boot.sh` (arma dos SD, recorre Palm OS, lanza DanaRun, captura PNG). Informe: `docs/DANA_EMUTOS_SD_BOOT_20261204.md`.
- Máquina: Vontar (armbian), `/home/spc/projects/dana/`. T no disponible. Aún no hay Dana física.

## Riesgos abiertos
- En EmuTOS el teclado no respondió a Ctrl+Z + `ls`; causa no investigada.
- Táctil resistivo de un punto: no admite cruz y botón a la vez.
- Compilador m68k: el Vontar no lo tiene; se compila en la nube (`apt install gcc-m68k-linux-gnu`).
- Rendimiento medido solo en `dana-diag`; falta una Dana física.

## Reglas
- Repo público: nunca subir ROM (Game Boy comerciales, Palm OS ni imágenes privadas) ni artwork con derechos.
- Antecedente: ficha FUT-DANA-GB (2026-10-30) en el plan maestro de Dana-OS3K; este alcance la sustituye en lo que difiera (sin `.sav`).
