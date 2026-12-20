BLOCKSDS ?= /home/tails1154/.wonderful/thirdparty/blocksds/core
WONDERFUL_TOOLCHAIN ?= /home/tails1154/.wonderful
ARM_NONE_EABI_PATH ?= $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/

PREFIX := $(ARM_NONE_EABI_PATH)arm-none-eabi-
CC := $(PREFIX)gcc
LD := $(PREFIX)gcc
SPECS := $(BLOCKSDS)/sys/crts/ds_arm9.specs
ARCH := -mthumb -mcpu=arm946e-s+nofp
INCLUDES := -I$(BLOCKSDS)/libs/dswifi/include -I$(BLOCKSDS)/libs/libnds/include
LIBDIRS := -L$(BLOCKSDS)/libs/dswifi/lib -L$(BLOCKSDS)/libs/libnds/lib
CFLAGS := -Wall -O2 $(ARCH) -ffunction-sections -fdata-sections $(INCLUDES) -D__NDS__ -D__BLOCKSDS__ -DARM9 -specs=$(SPECS)
LDFLAGS := $(ARCH) $(LIBDIRS) -specs=$(SPECS) -Wl,--gc-sections

ARM7 := $(BLOCKSDS)/sys/arm7/main_core/arm7_dswifi_maxmod.elf

.PHONY: all clean
all: nexus_launcher.nds nexus_downloader.nds

build/launcher.o: launcher/source/main.c
	mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/downloader.o: downloader/source/main.c
	mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/launcher.elf: build/launcher.o
	$(LD) -o $@ $^ $(LDFLAGS) -Wl,--start-group -ldswifi9 -lnds9 -lc -Wl,--end-group -Wl,-Map,build/launcher.map

build/downloader.elf: build/downloader.o
	$(LD) -o $@ $^ $(LDFLAGS) -Wl,--start-group -ldswifi9 -lnds9 -lc -Wl,--end-group -Wl,-Map,build/downloader.map

nexus_launcher.nds: build/launcher.elf icon-launcher.bmp
	$(BLOCKSDS)/tools/ndstool/ndstool -c $@ -7 $(ARM7) -9 $< -b icon-launcher.bmp "NEXUS;DPG launcher;tails1154"

nexus_downloader.nds: build/downloader.elf icon-downloader.bmp
	$(BLOCKSDS)/tools/ndstool/ndstool -c $@ -7 $(ARM7) -9 $< -b icon-downloader.bmp "NEXUS UPDATE;Downloader;tails1154"

clean:
	rm -rf build nexus_launcher.nds nexus_downloader.nds
