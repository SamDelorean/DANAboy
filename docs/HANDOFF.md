# Relevo — 2026-12-04

## Alcance (decidido)
- Proyecto independiente: emulador de Game Boy para AlphaSmart Dana, prueba de concepto.
- Arranca como EmuTOS (Palm OS -> DanaRun -> toma de control). Solo abre ROM `.gb`.
- Sin salida a Palm OS ni funciones extra.
- Pantalla: ver [README](../README.md). Imagen 1:1 al centro; "Danaboy" y cruz táctil a la izquierda; artwork y botones A/B a la derecha. Cruz y A/B por táctil y teclado.

## Pendiente de confirmar por el usuario
- Teclado: esquema de MAME (flechas, Alt izq. = A, Ctrl izq. = B, 1 = Start, 5 = Select) más alternativa X/Z/Enter/Shift derecho. Ver [README](../README.md).
- Primera prueba (2026-12-04): escrita y compilada (`make`), comprobada solo en el simulador de escritorio (`make preview`). Falta correrla en `dana-diag`.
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
- Primer paso tras la prueba de pantalla y controles: compilar el núcleo para la Dana y medir FPS en `dana-diag`.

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
- Compilador m68k: el usado para EmuTOS está en T; disponibilidad en Vontar sin comprobar.
- Núcleo Game Boy: elegido gb6 (ver abajo). Rendimiento en el 68000 a 33 MHz sin medir.

## Reglas
- Repo público: nunca subir ROM (Game Boy comerciales, Palm OS ni imágenes privadas) ni artwork con derechos.
- Antecedente: ficha FUT-DANA-GB (2026-10-30) en el plan maestro de Dana-OS3K; este alcance la sustituye en lo que difiera (sin `.sav`).
