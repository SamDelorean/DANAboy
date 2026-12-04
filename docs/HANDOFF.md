# Relevo — 2026-12-04

## Alcance (decidido)
- Proyecto independiente: emulador de Game Boy para AlphaSmart Dana, prueba de concepto.
- Arranca como EmuTOS (Palm OS -> DanaRun -> toma de control). Solo abre ROM `.gb`.
- Sin salida a Palm OS ni funciones extra.
- Pantalla: ver [README](../README.md). Imagen 1:1 al centro; "Danaboy" y cruz táctil a la izquierda; artwork y botones A/B a la derecha. Cruz y A/B por táctil y teclado.

## Pendiente de confirmar por el usuario
- Teclado: flechas = cruz, X = A, Z = B, Enter = Start, Shift derecho = Select.
- Primera prueba propuesta: programa nativo mínimo que dibuje la pantalla y reaccione a cruz/A/B (táctil y teclado), sin emular Game Boy.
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
