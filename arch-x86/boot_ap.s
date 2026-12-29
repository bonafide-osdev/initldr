;                ---- boot_ap.s ----
;  this source code (making up part of initldr)
;  is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
;  this code is covered by the BGL (BFOS Global License)

; Where the other processors start, in real mode. apic.c copies it into the
; first meg, so it only uses addresses from its own start (cs and ds)
extern smp_start
global bootap_start
global bootap_end

segment .rodata
[bits 16]
bootap_start:
	cli
	mov ax, cs
	mov ds, ax
	movzx eax, ax
	shl eax, 4 ; its physical address
	add [gdtr - bootap_start + 2], eax
	o32 lgdt [gdtr - bootap_start]
	mov eax, cr0
	or eax, 1
	mov cr0, eax
	mov ax, 0x10
	mov ds, ax
	jmp dword 0x08:smp_start

; Tiny GDT to get us in to pmode
gdtr:
	dw gdt_end-gdt-1        ; Length of the gdt
	dd gdt - bootap_start   ; physical address of gdt
gdt:
	dd 0,0
; Code descriptor 4Gb flat segment at 0000:0000h
	dw 0xffff
	dw 0x0000
	db 0x00
	db 0x9a
	db 0xcf
	db 0x00
; Data descriptor 4Gb flat segment at 0000:0000h
	dw 0xffff
	dw 0x0000
	db 0x00
	db 0x92
	db 0xcf
	db 0x00
gdt_end:
bootap_end:
