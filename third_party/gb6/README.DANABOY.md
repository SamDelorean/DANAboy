# gb6 (Gray Brick) inside DANAboy

Copy of [mlaux/gb6](https://github.com/mlaux/gb6), commit
`a958ed26efe0a1841fb4c190a6aca48f2058586d` (2026-11-17), GPLv3 (see `LICENSE`).

- `src/` and `compiler/`: Game Boy core and Game Boy -> 68k JIT translator, unmodified
  (without the tests or Musashi).
- `system6/`: only the Mac frontend pieces that don't depend on the Toolbox
  (`jit.c`, `cache.c`, `dispatcher_asm.c`, `lcd_render_bg.s` and headers), unmodified.

What the Mac frontend provided comes from DANAboy instead: `src/main.c` (loop, LCD,
keyboard), `src/gb_port.c` (minimal libc, JIT arena, clock, settings) and the
headers in `src/port/`, which replace libc and the Toolbox.
