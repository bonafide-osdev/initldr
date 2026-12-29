;                ---- enter.s ----
;  this source code (making up part of initldr)
;  is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
;  this code is covered by the BGL (BFOS Global License)

segment .text

; void enter_kernel(pointer pd, pointer stack, pointer start,
;	struct initldr_s *info): switch paging and 64-bit mode on, and start the
; kernel, with info in rbx. (All of this has to be in the page that migrate_system
; maps)
align 256
global enter_kernel
enter_kernel:
	mov eax, [esp + 4] ; (the page tables are below 4 gig)
	mov cr3, eax
	mov eax, cr4
	or eax, 1 << 5 ; PAE: 64-bit entries in the page tables
	mov cr4, eax
	mov ecx, 0xC0000080 ; EFER
	rdmsr
	or eax, 1 << 8 ; LME: 64-bit mode, once paging is on
	wrmsr
	lgdt [gdtr64]

	; The stack isn't mapped, so it's the last time for that
	mov ecx, [esp + 12]
	mov edx, [esp + 16]
	mov esi, [esp + 20]
	mov edi, [esp + 24]
	mov ebx, [esp + 28]
	mov eax, cr0
	or eax, 0x80000000
	mov cr0, eax
	jmp 0x08:.long_mode

bits 64
.long_mode:
	mov ax, 0x10
	mov ds, ax
	mov es, ax
	mov ss, ax
	xor eax, eax
	mov fs, ax
	mov gs, ax
	; (moving 32 bits clears the top half)
	mov ebx, ebx
	mov ecx, ecx
	shl rdx, 32
	lea rsp, [rcx + rdx]
	mov esi, esi
	shl rdi, 32
	add rsi, rdi
	xor ebp, ebp
	jmp rsi
bits 32

align 8
gdt64:
	dq 0
	dq 0x00AF9A000000FFFF ; 64-bit code
	dq 0x00CF92000000FFFF ; data
gdt64_end:
	dw 0 ; (to align the address in it)
gdtr64:
	dw gdt64_end - gdt64 - 1
	dd gdt64
