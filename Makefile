# DANAboy - primera prueba (pantalla y controles), imagen para DanaRun.
CROSS   ?= m68k-linux-gnu-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
CFLAGS  := -m68000 -Os -ffreestanding -fno-builtin -fno-pic -fno-asynchronous-unwind-tables \
           -Wall -Wextra -std=gnu99 -Isrc
LDFLAGS := -nostdlib -static -Wl,-T,src/link.ld -Wl,--build-id=none -Wl,-Map,build/danaboy.map
OBJS    := build/start.o build/main.o build/app.o build/dana_hw.o build/libgcc.o

all: build/kernel.img

build:
	mkdir -p build

build/%.o: src/%.c src/hw.h src/app.h src/assets.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/start.o: src/start.S | build
	$(CC) -m68000 -c $< -o $@

build/danaboy.elf: $(OBJS) src/link.ld
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $@

# kernel.img: imagen plana que DanaRun carga de la tarjeta (max. 256 KB).
build/kernel.img: build/danaboy.elf
	$(OBJCOPY) -O binary $< $@
	@size=$$(stat -c %s $@); echo "kernel.img: $$size bytes"; \
	  test $$size -le 262144 || { echo "kernel.img supera 256 KB"; exit 1; }

# Tarjeta SD de prueba (64 MiB, MBR/FAT16) para DanaRun: /KERNEL.IMG y
# /PALM/LAUNCHER/DANARUN.PRC. Usa tools/make_dana_boot_sd.py de DANA-emu.
DANA_EMU ?= ../DANA-emu
DANARUN_URL := https://raw.githubusercontent.com/davidgiven/emutos/9c42ef0f2c2fa9d1e217fced9da68901b2326e8b/tools/danarun/danarun.prc
build/danarun.prc: | build
	curl -fsSL -o $@ $(DANARUN_URL)
	test "$$( (printf 'blob %d\0' $$(stat -c%s $@); cat $@) | sha1sum | cut -d' ' -f1)" = 37bb786229b6aafa0965750291b52b50e66f2d76

sd: build/kernel.img build/danarun.prc
	python3 -I $(DANA_EMU)/tools/make_dana_boot_sd.py build/DANABOY.img DANABOY \
	  build/kernel.img=/KERNEL.IMG build/danarun.prc=/PALM/LAUNCHER/DANARUN.PRC
	@echo "build/DANABOY.img lista"

# Regenerar la pantalla en 2 bpp (Pillow + DejaVu). LOGO=ruta.png opcional.
assets:
	python3 tools/genassets.py $(if $(LOGO),--logo $(LOGO)) > src/assets.h

# Simulador de escritorio: capturas en build/preview/*.pgm
preview: | build
	mkdir -p build/preview
	cc -Wall -Wextra -O2 -Isrc -o build/preview/preview tools/preview.c src/app.c
	build/preview/preview build/preview

clean:
	rm -f build/*.o build/*.elf build/*.img build/*.map

.PHONY: all assets preview sd clean
