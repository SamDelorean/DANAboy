# DANAboy


**Estado (2026-12-04):** primera prueba de pantalla y controles (sin emulación), sin probar aún en `dana-diag`. Para retomar: [docs/HANDOFF.md](docs/HANDOFF.md).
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

## Teclado (propuesto, sin confirmar)
Esquema de MAME para Game Boy, más una alternativa; las dos funcionan a la vez.

| Game Boy | MAME / Dana | Alternativa |
| --- | --- | --- |
| Cruz | Flechas | |
| A | Alt izquierdo | X |
| B | Ctrl izquierdo | Z |
| Start | 1 | Enter |
| Select | 5 | Shift derecho |

El táctil resistivo lee un solo punto: dirección y botón a la vez requieren teclado (o mezclar ambos).

## Primera prueba: pantalla y controles
![Prueba](docs/prueba_controles_2x.png)

Programa autónomo (`kernel.img` para DanaRun) que dibuja la pantalla en 4 grises y resalta cada control al pulsarlo, por teclado o táctil. En el centro: los 4 grises, un bloque que mueve la cruz (Start lo centra; A o B lo ponen gris), la lectura X/Y del lápiz e indicadores SEL/START/B/A.

- Compilar: `make` (necesita `gcc-m68k-linux-gnu`). Sale `build/kernel.img`; se copia como `/KERNEL.IMG` en la tarjeta de DanaRun.
- Tarjeta SD lista para DanaRun: `make sd DANA_EMU=ruta/a/DANA-emu` crea `build/DANABOY.img` (64 MiB, FAT16, con `/KERNEL.IMG` y `/PALM/LAUNCHER/DANARUN.PRC`).
- En `dana-diag` (Vontar): `make sd DANA_EMU=../DANA-emu` y luego `tools/diag/run-danaboy-diag.sh ../DANA-emu salida [--ventana]`. Arranca Palm OS, toca DanaRun, pulsa todos los controles y guarda capturas PNG de 2 bpp.
- Simulador de escritorio sin hardware: `make preview` (capturas en `build/preview/`).
- Regenerar la pantalla: `make assets` (Pillow, DejaVu); con `LOGO=ruta.png` pega el rótulo definitivo.
- Código del LCD, teclado y táctil adaptado de EmuTOS (GPLv2+). DANAboy se distribuye bajo GPLv3 ([COPYING](COPYING)).

La imagen central y el artwork son marcadores. Regenerar con `cd docs && python3 mockup.py` (Pillow, fuentes DejaVu).
