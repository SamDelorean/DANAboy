# DANAboy - Game Boy emulator (gb6 core) for the AlphaSmart Dana.
# `make`              -> build/danaboy.bin (program, no ROM)
# `make ROM=game.gb`  -> also build/kernel.img (program + ROM, 256 KB max),
#                        built by tools/pack_rom.py (no compiler needed).
# `make controls-test` -> build/kernel_test.img (screen and controls test).
CROSS   ?= m68k-linux-gnu-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
GCCINC  := $(shell $(CC) -print-file-name=include)
GB6     := third_party/gb6
ROM     ?=
FRAME_SKIP ?= 1
SOUND ?= 1

# m68k-linux GCC 13 merges byte accesses into movew even when the address may
# be odd (address error on the 68000): stores (store-merging) and loads like
# p[0] | p[1] << 8 (the bswap pass, part of expensive-optimizations).
BASEFLAGS := -m68000 -mstrict-align -fno-store-merging -fno-expensive-optimizations -ffreestanding -fno-builtin -fno-pic -fno-delete-null-pointer-checks -fno-asynchronous-unwind-tables \
             -ffunction-sections -fdata-sections -std=gnu99
CFLAGS  := $(BASEFLAGS) -Os -Wall -Wextra -Isrc
# Unmodified gb6 core: our own headers (src/port) replace libc and the Mac Toolbox.
GBFLAGS := $(BASEFLAGS) -nostdinc -isystem $(GCCINC) -Isrc/port -Isrc \
           -I$(GB6)/src -I$(GB6)/compiler -I$(GB6)/system6 \
           -DBG_TILES_IN_ASM -DGB6_NO_PRINTF -DFRAME_SKIP=$(FRAME_SKIP) -DSOUND=$(SOUND)
LDFLAGS := -nostdlib -static -Wl,-T,src/link.ld -Wl,--build-id=none -Wl,--gc-sections

GB6_SRC := dmg lcd lcd_cgb cgb audio rom rom_patches mbc
GB6_COMP := compiler emitters branches interop flags cb_prefix reg_loads mem_loads \
            alu instructions stack timing
GB6_SYS := jit cache dispatcher_asm
GB6_OBJS := $(GB6_SRC:%=build/gb6/src_%.o) $(GB6_COMP:%=build/gb6/comp_%.o) \
            $(GB6_SYS:%=build/gb6/sys_%.o) build/gb6/lcd_render_bg.o
EMU_OBJS := build/start.o build/main.o build/gb_port.o build/sound.o build/sdcard.o build/app.o build/dana_hw.o \
            build/libgcc.o build/gb_glue.o $(GB6_OBJS)
TEST_OBJS := build/start.o build/controls_test_main.o build/app.o build/dana_hw.o build/libgcc.o

all: build/danaboy.bin $(if $(ROM),build/kernel.img)

build build/gb6:
	mkdir -p $@

HDRS := src/hw.h src/app.h src/assets.h src/gb_port.h src/sound.h src/sdcard.h

build/main.o build/gb_port.o build/sound.o build/sdcard.o: build/%.o: src/%.c $(HDRS) | build
	$(CC) $(GBFLAGS) -O2 -Wall -c $< -o $@

build/%.o: src/%.c $(HDRS) | build
	$(CC) $(CFLAGS) -c $< -o $@

build/start.o build/gb_glue.o: build/%.o: src/%.S | build
	$(CC) -m68000 -c $< -o $@

# gb6: core at -O2 (-O3 on the Mac); the JIT translator at -Os, as upstream.
build/gb6/src_%.o: $(GB6)/src/%.c | build/gb6
	$(CC) $(GBFLAGS) -O2 -c $< -o $@
build/gb6/sys_%.o: $(GB6)/system6/%.c | build/gb6
	$(CC) $(GBFLAGS) -O2 -c $< -o $@
build/gb6/comp_%.o: $(GB6)/compiler/%.c | build/gb6
	$(CC) $(GBFLAGS) -Os -c $< -o $@
build/gb6/lcd_render_bg.o: $(GB6)/system6/lcd_render_bg.s | build/gb6
	$(CC) -m68000 -c $< -o $@

build/danaboy.elf: $(EMU_OBJS) src/link.ld
	$(CC) $(CFLAGS) $(LDFLAGS) -Wl,-Map,build/danaboy.map $(EMU_OBJS) -o $@

build/controls_test.elf: $(TEST_OBJS) src/link.ld
	$(CC) $(CFLAGS) $(LDFLAGS) -Wl,-Map,build/controls_test.map $(TEST_OBJS) -o $@

# kernel.img: flat image that DanaRun loads from the card (256 KB max).
define MKIMG
	$(OBJCOPY) -O binary $< $@
	@size=$$(stat -c %s $@); echo "$@: $$size bytes"; \
	  test $$size -le 262144 || { echo "$@ is larger than 256 KB"; exit 1; }
endef
build/danaboy.bin: build/danaboy.elf
	$(MKIMG)

# The ROM never goes into the repository: it is appended after the program.
build/kernel.img: build/danaboy.bin FORCE
	@test -n "$(ROM)" || { echo "Missing ROM: make ROM=path/game.gb (see README)"; exit 1; }
	python3 -I tools/pack_rom.py build/danaboy.bin "$(ROM)" $@
build/kernel_test.img: build/controls_test.elf
	$(MKIMG)

controls-test: build/kernel_test.img

# SD card image (64 MiB, MBR/FAT16) for DanaRun: /KERNEL.IMG and
# /PALM/LAUNCHER/DANARUN.PRC. Uses tools/make_dana_boot_sd.py from DANA-emu.
# KERNEL=build/kernel.img (with appended ROM) or build/kernel_test.img (controls test).
DANA_EMU ?= ../DANA-emu
KERNEL ?= build/danaboy.bin
DANARUN_URL := https://raw.githubusercontent.com/davidgiven/emutos/9c42ef0f2c2fa9d1e217fced9da68901b2326e8b/tools/danarun/danarun.prc
build/danarun.prc: | build
	curl -fsSL -o $@ $(DANARUN_URL)
	test "$$( (printf 'blob %d\0' $$(stat -c%s $@); cat $@) | sha1sum | cut -d' ' -f1)" = 37bb786229b6aafa0965750291b52b50e66f2d76

sd: $(KERNEL) build/danarun.prc
	python3 -I $(DANA_EMU)/tools/make_dana_boot_sd.py build/DANABOY.img DANABOY \
	  $(KERNEL)=/KERNEL.IMG build/danarun.prc=/PALM/LAUNCHER/DANARUN.PRC
	@echo "build/DANABOY.img ready"

# Regenerate the 2 bpp screen (Pillow + DejaVu). Optional LOGO=path.png.
assets:
	python3 tools/genassets.py $(if $(LOGO),--logo $(LOGO)) > src/assets.h

# Desktop simulator of the controls test: screenshots in build/preview/*.pgm
preview: | build
	mkdir -p build/preview
	cc -Wall -Wextra -O2 -Isrc -o build/preview/preview tools/preview.c src/app.c
	build/preview/preview build/preview

clean:
	rm -rf build/*.o build/gb6 build/*.elf build/*.img build/*.map build/*.bin

FORCE:
.PHONY: all assets preview controls-test sd clean FORCE
