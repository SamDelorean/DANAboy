# DANAboy


**Estado (2026-12-04):** diseño de pantalla; sin código del emulador todavía. Para retomar: [docs/HANDOFF.md](docs/HANDOFF.md).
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

## Propuesto, sin confirmar
- Teclado: flechas = cruz, X = A, Z = B, Enter = Start, Shift derecho = Select.
- El táctil resistivo lee un solo punto: dirección y botón a la vez requieren teclado (o mezclar ambos).

La imagen central y el artwork son marcadores. Regenerar con `cd docs && python3 mockup.py` (Pillow, fuentes DejaVu).
