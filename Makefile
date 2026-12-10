.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
CROSS_COMPILE := arm-none-eabi-
CC := $(CROSS_COMPILE)gcc
OBJCOPY := $(CROSS_COMPILE)objcopy
SIZE := $(CROSS_COMPILE)size
ROOT := .
ARCH := -mcpu=cortex-a8 -marm -mfloat-abi=soft -mno-unaligned-access
CPPFLAGS := -include include/lwipopts.h -I. -Iinclude \
    -I$(ROOT)/drivers_C -I$(ROOT)/drivers_C/include \
    -I$(ROOT)/soc -I$(ROOT)/lwip \
    -I$(ROOT)/lwip/src/include -I$(ROOT)/lwip/src/include/ipv4 \
    -I$(ROOT)/lwip/ports/cpsw/include -I$(ROOT)/lwip/ports/cpsw/netif
CFLAGS := $(ARCH) -std=gnu11 -O2 -g -Wall -Wextra -ffreestanding \
    -fno-builtin -fno-tree-loop-distribute-patterns -fno-stack-protector \
    -fno-pie -fcommon -ffunction-sections -fdata-sections \
    -fno-unwind-tables -fno-asynchronous-unwind-tables
LDFLAGS := $(ARCH) -nostdlib -nostartfiles -static \
    -Wl,--build-id=none,--gc-sections,-T,linker.ld,-Map,rts.map
OBJECTS := build/startup.o build/main.o build/platform.o build/runtime.o \
    build/net_stack.o build/eth.o build/eth_hwif.o build/mdio_min.o build/phy_min.o

.PHONY: all clean
all: app rts.elf
build:
	mkdir -p $@
$(OBJECTS): Makefile include/lwipopts.h | build
build/%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@
build/startup.o: startup.S
	$(CC) $(ARCH) -g -c $< -o $@
build/eth.o: $(ROOT)/drivers/eth.s
	$(CC) $(ARCH) -g -c $< -o $@
build/eth_hwif.o: $(ROOT)/drivers_C/eth_hwif.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@
rts.elf: $(OBJECTS) linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) -lgcc
	$(SIZE) $@
app: rts.elf
	$(OBJCOPY) -O binary $< $@
clean:
	rm -rf build app rts.elf rts.map
-include $(OBJECTS:.o=.d)
