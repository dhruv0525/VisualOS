; SPDX-License-Identifier: MIT
;
; VisualOS - user_embed.asm
;
; Purpose:
;   Embeds the user program ELF image into the kernel binary.
;
; Responsibility:
;   Incbin's the freshly built user/hello.elf and exports its bounds so
;   the kernel ELF loader can locate and parse the image.
;
; Milestone:
;   M5 - System Calls and User Mode

bits 32
section .data

global hello_elf_start
global hello_elf_end

hello_elf_start:
    incbin "build/user/hello.elf"
hello_elf_end:
