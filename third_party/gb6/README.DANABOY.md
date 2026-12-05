# gb6 (Gray Brick) dentro de DANAboy

Copia de [mlaux/gb6](https://github.com/mlaux/gb6), commit
`a958ed26efe0a1841fb4c190a6aca48f2058586d` (2026-11-17), GPLv3 (ver `LICENSE`).

- `src/` y `compiler/`: núcleo y traductor JIT Game Boy -> 68k, sin cambios
  (sin las pruebas ni Musashi).
- `system6/`: solo las piezas del frontend Mac que no dependen de la Toolbox
  (`jit.c`, `cache.c`, `dispatcher_asm.c`, `lcd_render_bg.s` y cabeceras), sin cambios.

Lo que el frontend Mac aportaba lo pone DANAboy: `src/main.c` (bucle, LCD,
teclado), `src/gb_port.c` (libc mínima, arena JIT, reloj, ajustes) y las
cabeceras de `src/port/`, que sustituyen a la libc y a la Toolbox.
