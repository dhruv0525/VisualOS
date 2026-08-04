; SPDX-License-Identifier: MIT
;
; VisualOS
;
; File: multiboot_header.asm
; Purpose:
;     Multiboot2 header recognized by GRUB.
;
; Milestone:
;     M0-A2

section .multiboot
align 8

MB2_MAGIC    equ 0xE85250D6
MB2_ARCH     equ 0
MB2_LENGTH   equ header_end - header_start
MB2_CHECKSUM equ -(MB2_MAGIC + MB2_ARCH + MB2_LENGTH)

header_start:

    ; Multiboot2 magic number
    dd MB2_MAGIC

    ; Architecture (0 = i386)
    dd MB2_ARCH

    ; Total header length
    dd MB2_LENGTH

    ; Checksum
    dd MB2_CHECKSUM

    ; Required end tag
    dw 0
    dw 0
    dd 8

header_end: