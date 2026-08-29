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
#   M1 - Core Kernel Foundations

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
# Linker
###############################################################################

LINKER_SCRIPT := linker.ld

###############################################################################
# Source Files
###############################################################################

ASM_SOURCES := \
	boot/boot.asm \
	boot/multiboot_header.asm

C_SOURCES := \
	kernel.c \
	drivers/vga_text.c \
	drivers/serial.c \
	diagnostics/panic.c \
	lib/string.c \
	lib/printf.c

###############################################################################
# Object Files
###############################################################################

ASM_OBJECTS := \
	$(OBJ_DIR)/boot.o \
	$(OBJ_DIR)/multiboot_header.o

C_OBJECTS := \
	$(OBJ_DIR)/kernel.o \
	$(OBJ_DIR)/vga_text.o \
	$(OBJ_DIR)/serial.o \
	$(OBJ_DIR)/panic.o \
	$(OBJ_DIR)/string.o \
	$(OBJ_DIR)/printf.o

OBJECTS := \
	$(ASM_OBJECTS) \
	$(C_OBJECTS)

###############################################################################
# Output
###############################################################################

TARGET := $(BUILD_DIR)/kernel.elf

###############################################################################
# Compiler Flags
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
# Linking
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

$(OBJ_DIR)/serial.o: drivers/serial.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/string.o: lib/string.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -fno-builtin-memcpy -fno-builtin-memset -c $< -o $@

$(OBJ_DIR)/printf.o: lib/printf.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/panic.o: diagnostics/panic.c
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