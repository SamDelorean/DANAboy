# DANAboy


**Versión 0.1.0 (2026-12-05), primera entrega.** Emulador de Game Boy (DMG) para la AlphaSmart Dana con el núcleo [gb6](https://github.com/mlaux/gb6) (JIT Game Boy -> 68000): ROM desde la tarjeta SD, 4 grises, teclado y táctil, sonido por PWM1. **Probado solo en el emulador `dana-diag`; todavía no en una Dana física.** Para retomar el desarrollo: [docs/HANDOFF.md](docs/HANDOFF.md).

## Uso rápido
1. Descarga `DANABOY_v0.1.0.img.xz` de la [release v0.1.0](https://github.com/SamDelorean/DANAboy/releases/tag/v0.1.0), descomprímela (`xz -d`) y grábala en una tarjeta SD (64 MiB, FAT16). Lleva `/KERNEL.IMG` (DANAboy) y `/PALM/LAUNCHER/DANARUN.PRC` (lanzador de EmuTOS).
   - O en una tarjeta FAT propia: copia `danaboy-v0.1.0.bin` como `/KERNEL.IMG` y `danarun.prc` en `/PALM/LAUNCHER/`.
2. Copia **tu** ROM `.gb` en la raíz de la tarjeta (o en la otra ranura). Se carga la primera `.GB` que aparezca (nombre 8.3). No se distribuye ninguna ROM.
3. En la Dana, abre DanaRun desde el lanzador de Palm OS. DANAboy arranca solo y corre el juego; para salir, reinicia la Dana.

Comprobado en `dana-diag`: cpu_instrs y dmg-acid2 (ROM libres) y un juego comercial de 512 KB, de 20 a 46 FPS según el juego, con sonido.

Programa nativo que arranca como EmuTOS (DanaRun) y solo abre ROM `.gb`. Sin salida ni funciones extra.

Proyecto independiente: no forma parte de DANA-emu ni de Dana-OS3K; `dana-diag` se usa solo como plataforma de prueba.

![Maqueta](docs/danaboy_vista_3x.png)

LCD 560x160, 4 grises. Coordenadas en píxeles (x, y, ancho x alto).

| Zona | Posición | Contenido |
| --- | --- | --- |
| Izquierda | x 0–199 | Rótulo original "Danaboy"; cruz táctil debajo, 96x96 en (52, 54), brazos de 30 px |
| Centro | (200, 8) 160x144 | Imagen Game Boy 1:1 |
| Derecha, arriba | (398, 7) 124x68 | Artwork de la ROM |
| Derecha, abajo | B centro (428, 124); A centro (494, 108); diámetro 52 | Botones táctiles |

Cruz y botones A/B responden al táctil y al teclado.

## Teclado
Esquema de MAME para Game Boy, más una alternativa; las dos funcionan a la vez.

| Game Boy | MAME / Dana | Alternativa |
| --- | --- | --- |
| Cruz | Flechas | |
| A | Alt izquierdo | X |
| B | Ctrl izquierdo | Z |
| Start | 1 | Enter |
| Select | 5 | Shift derecho |

El táctil resistivo lee un solo punto: dirección y botón a la vez requieren teclado (o mezclar ambos).

## Emulador
- Núcleo: gb6 sin cambios en [`third_party/gb6`](third_party/gb6/README.DANABOY.md). DANAboy pone el bucle, el LCD, el teclado, la SD y el sonido (`src/main.c`, `src/gb_port.c`, `src/gb_glue.S`, `src/sdcard.c`, `src/sound.c`).
- Compilar: `make` (necesita `gcc-m68k-linux-gnu`). Sale `build/danaboy.bin`; se copia como `/KERNEL.IMG` en la tarjeta de DanaRun.
- ROM: la primera `.GB` del directorio raíz de cualquiera de las dos tarjetas (FAT16/FAT32, nombre 8.3). Sin límite de 256 KB; hoy entra hasta ~700 KB.
- Opcional: `make ROM=juego.gb` pega una ROM pequeña al final de `kernel.img` (`tools/pack_rom.py`, máximo 256 KB en total).
- Solo Game Boy original (DMG), sin partidas guardadas. `FRAME_SKIP=1` (por defecto) dibuja uno de cada dos cuadros; `SOUND=0` quita el sonido.
- En `dana-diag`: `LUA=danaboy_gb.lua SD2=tarjeta_con_rom.img tools/diag/run-danaboy-diag.sh ../DANA-emu salida`. Las estadísticas (FPS con el tiempo emulado, muestras de sonido) quedan en `danarun.txt`.

## Primera prueba: pantalla y controles
![Prueba](docs/prueba_controles_2x.png)

Programa autónomo (`kernel.img` para DanaRun) que dibuja la pantalla en 4 grises y resalta cada control al pulsarlo, por teclado o táctil. En el centro: los 4 grises, un bloque que mueve la cruz (Start lo centra; A o B lo ponen gris), la lectura X/Y del lápiz e indicadores SEL/START/B/A.

- Compilar: `make prueba`. Sale `build/kernel_prueba.img`.
- Tarjeta SD lista para DanaRun: `make sd KERNEL=build/kernel_prueba.img DANA_EMU=ruta/a/DANA-emu` crea `build/DANABOY.img` (64 MiB, FAT16, con `/KERNEL.IMG` y `/PALM/LAUNCHER/DANARUN.PRC`).
- En `dana-diag` (Vontar): `make sd KERNEL=build/kernel_prueba.img DANA_EMU=../DANA-emu` y luego `tools/diag/run-danaboy-diag.sh ../DANA-emu salida [--ventana]`. Arranca Palm OS, toca DanaRun, pulsa todos los controles y guarda capturas PNG de 2 bpp.
- Simulador de escritorio sin hardware: `make preview` (capturas en `build/preview/`).
- Regenerar la pantalla: `make assets` (Pillow, DejaVu); con `LOGO=ruta.png` pega el rótulo definitivo.
- Código del LCD, teclado y táctil adaptado de EmuTOS (GPLv2+). DANAboy se distribuye bajo GPLv3 ([COPYING](COPYING)).

La imagen central y el artwork son marcadores. Regenerar con `cd docs && python3 mockup.py` (Pillow, fuentes DejaVu).
