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
	boot/multiboot_header.asm \
	arch/x86/gdt_flush.asm \
	arch/x86/idt_flush.asm \
	arch/x86/isr_stubs.asm \
	arch/x86/tss_flush.asm \
	process/context_switch.asm \
	syscall/syscall_isr.asm \
	user_embed.asm

C_SOURCES := \
	kernel.c \
	drivers/vga_text.c \
	drivers/serial.c \
	drivers/timer.c \
	diagnostics/panic.c \
	interrupts/interrupt_manager.c \
	memory/pmm.c \
	memory/paging.c \
	memory/vmm.c \
	memory/heap.c \
	memory/page_fault.c \
	arch/x86/gdt.c \
	arch/x86/idt.c \
	arch/x86/isr.c \
	arch/x86/pic.c \
	arch/x86/tss.c \
	process/process.c \
	process/elf_loader.c \
	scheduler/scheduler.c \
	syscall/syscall.c \
	events/event_transport.c \
	events/event_emit.c \
	lib/string.c \
	lib/printf.c

###############################################################################
# Object Files
###############################################################################

ASM_OBJECTS := \
	$(OBJ_DIR)/boot.o \
	$(OBJ_DIR)/multiboot_header.o \
	$(OBJ_DIR)/gdt_flush.o \
	$(OBJ_DIR)/idt_flush.o \
	$(OBJ_DIR)/isr_stubs.o \
	$(OBJ_DIR)/tss_flush.o \
	$(OBJ_DIR)/context_switch.o \
	$(OBJ_DIR)/syscall_isr.o \
	$(OBJ_DIR)/user_embed.o

C_OBJECTS := \
	$(OBJ_DIR)/kernel.o \
	$(OBJ_DIR)/vga_text.o \
	$(OBJ_DIR)/serial.o \
	$(OBJ_DIR)/timer.o \
	$(OBJ_DIR)/panic.o \
	$(OBJ_DIR)/interrupt_manager.o \
	$(OBJ_DIR)/pmm.o \
	$(OBJ_DIR)/paging.o \
	$(OBJ_DIR)/vmm.o \
	$(OBJ_DIR)/heap.o \
	$(OBJ_DIR)/page_fault.o \
	$(OBJ_DIR)/gdt.o \
	$(OBJ_DIR)/idt.o \
	$(OBJ_DIR)/isr.o \
	$(OBJ_DIR)/pic.o \
	$(OBJ_DIR)/tss.o \
	$(OBJ_DIR)/process.o \
	$(OBJ_DIR)/elf_loader.o \
	$(OBJ_DIR)/scheduler.o \
	$(OBJ_DIR)/syscall.o \
	$(OBJ_DIR)/event_transport.o \
	$(OBJ_DIR)/event_emit.o \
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

$(OBJ_DIR)/timer.o: drivers/timer.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/interrupt_manager.o: interrupts/interrupt_manager.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/pmm.o: memory/pmm.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/paging.o: memory/paging.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/vmm.o: memory/vmm.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/heap.o: memory/heap.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/page_fault.o: memory/page_fault.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/gdt.o: arch/x86/gdt.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/idt.o: arch/x86/idt.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/isr.o: arch/x86/isr.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/pic.o: arch/x86/pic.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/tss.o: arch/x86/tss.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/process.o: process/process.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/elf_loader.o: process/elf_loader.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/syscall.o: syscall/syscall.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/scheduler.o: scheduler/scheduler.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/event_transport.o: events/event_transport.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/event_emit.o: events/event_emit.c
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

$(OBJ_DIR)/gdt_flush.o: arch/x86/gdt_flush.asm
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

$(OBJ_DIR)/idt_flush.o: arch/x86/idt_flush.asm
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

$(OBJ_DIR)/isr_stubs.o: arch/x86/isr_stubs.asm
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

$(OBJ_DIR)/tss_flush.o: arch/x86/tss_flush.asm
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

$(OBJ_DIR)/context_switch.o: process/context_switch.asm
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

$(OBJ_DIR)/syscall_isr.o: syscall/syscall_isr.asm
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

###############################################################################
# User Program (ring-3 ELF demo)
###############################################################################

$(BUILD_DIR)/user/hello.elf: user/hello.c user/user.ld
	@mkdir -p $(BUILD_DIR)/user
	$(CC) -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin \
		-nostdlib -static -nodefaultlibs \
		-Wl,-T,user/user.ld -Wl,--build-id=none \
		-o $@ user/hello.c

$(OBJ_DIR)/user_embed.o: user_embed.asm $(BUILD_DIR)/user/hello.elf
	@mkdir -p $(OBJ_DIR)
	$(AS) $(NASMFLAGS) $< -o $@

###############################################################################
# Clean
###############################################################################

clean:
	rm -rf $(BUILD_DIR)