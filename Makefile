ZIG ?= python3 -m ziglang
CC := $(ZIG) cc
OBJCOPY := $(ZIG) objcopy
PYTHON ?= python3

TARGET9 := --target=arm-freestanding-eabi -mcpu=arm946e_s -mfloat-abi=soft
TARGET7 := --target=arm-freestanding-eabi -mcpu=arm7tdmi -mfloat-abi=soft
CFLAGS := -ffreestanding -nostdlib -fno-stack-protector -O2 -Wall -Wextra -Isource

VPATH = source/arm9 source/arm7 source/rt source/game

BUILD := build

ARM9_OBJ := $(BUILD)/arm9/crt9.o $(BUILD)/arm9/video.o $(BUILD)/arm9/main.o $(BUILD)/arm9/battle.o $(BUILD)/arm9/rt.o
ARM7_OBJ := $(BUILD)/arm7/crt7.o $(BUILD)/arm7/main.o $(BUILD)/arm7/rt.o

.PHONY: all test clean

all: nds

nds: $(BUILD)/aether-knights.nds

$(BUILD)/arm9/main.o: source/arm9/main.c
	@mkdir -p $(dir $@)
	$(CC) $(TARGET9) $(CFLAGS) -c $< -o $@

$(BUILD)/arm7/main.o: source/arm7/main.c
	@mkdir -p $(dir $@)
	$(CC) $(TARGET7) $(CFLAGS) -c $< -o $@

$(BUILD)/arm9/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(TARGET9) $(CFLAGS) -c $< -o $@

$(BUILD)/arm9/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(TARGET9) $(CFLAGS) -c $< -o $@

$(BUILD)/arm7/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(TARGET7) $(CFLAGS) -c $< -o $@

$(BUILD)/arm7/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(TARGET7) $(CFLAGS) -c $< -o $@

$(BUILD)/aether-knights_arm9.elf: source/arm9/arm9.ld $(ARM9_OBJ)
	$(CC) $(TARGET9) $(CFLAGS) -T source/arm9/arm9.ld $(ARM9_OBJ) -o $@

$(BUILD)/aether-knights_arm7.elf: source/arm7/arm7.ld $(ARM7_OBJ)
	$(CC) $(TARGET7) $(CFLAGS) -T source/arm7/arm7.ld $(ARM7_OBJ) -o $@

$(BUILD)/arm9.bin: $(BUILD)/aether-knights_arm9.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/arm7.bin: $(BUILD)/aether-knights_arm7.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/aether-knights.nds: $(BUILD)/arm9.bin $(BUILD)/arm7.bin
	$(PYTHON) tools/buildnds.py --arm9 $(BUILD)/arm9.bin --arm7 $(BUILD)/arm7.bin -o $@

test: $(BUILD)/test_battle
	$(BUILD)/test_battle

$(BUILD)/test_battle: tests/test_battle.c source/game/battle.c
	@mkdir -p $(dir $@)
	gcc -std=c99 -Wall -Wextra -Isource -o $@ tests/test_battle.c source/game/battle.c

clean:
	rm -rf $(BUILD)
