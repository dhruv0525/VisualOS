# SPDX-License-Identifier: MIT
#
# VisualOS
#
# File: kernel/Makefile
# Purpose:
#   Build the VisualOS kernel ELF image.
#
# Responsibilities:
#   - Assemble NASM sources
#   - Compile C sources
#   - Link the final kernel ELF
#
# Milestone:
#   M0-A3

###############################################################################
# Toolchain
###############################################################################

CC := i686-elf-gcc
LD := i686-elf-gcc
AS := nasm

###############################################################################
# Directories
###############################################################################

BUILD_DIR := build
OBJ_DIR := $(BUILD_DIR)/obj

###############################################################################
# Files
###############################################################################

LINKER_SCRIPT := linker.ld

ASM_SOURCES := \
	boot/boot.asm \
	boot/multiboot_header.asm

C_SOURCES := \
	kernel.c \
	drivers/vga_text.c

ASM_OBJECTS := \
	$(OBJ_DIR)/boot.o \
	$(OBJ_DIR)/multiboot_header.o

C_OBJECTS := \
	$(OBJ_DIR)/kernel.o \
	$(OBJ_DIR)/vga_text.o

OBJECTS := \
	$(ASM_OBJECTS) \
	$(C_OBJECTS)

TARGET := $(BUILD_DIR)/kernel.elf

###############################################################################
# Flags
###############################################################################

CFLAGS := \
	-std=gnu11 \
	-ffreestanding \
	-O2 \
	-Wall \
	-Wextra \
	-fno-stack-protector \
	-fno-pic \
	-m32

LDFLAGS := \
	-T $(LINKER_SCRIPT) \
	-ffreestanding \
	-nostdlib \
	-lgcc

NASMFLAGS := \
	-f elf32

###############################################################################
# Targets
###############################################################################

.PHONY: all clean

all: $(TARGET)

###############################################################################
# Link
###############################################################################

$(TARGET): $(OBJECTS)
	@mkdir -p $(BUILD_DIR)
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)

###############################################################################
# C Compilation
###############################################################################

$(OBJ_DIR)/kernel.o: kernel.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/vga_text.o: drivers/vga_text.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

###############################################################################
# Assembly
###############################################################################

$(OBJ_DIR)/boot.o: boot/boot.asm
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

$(OBJ_DIR)/multiboot_header.o: boot/multiboot_header.asm
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

###############################################################################
# Clean
###############################################################################

clean:
	rm -rf $(BUILD_DIR)