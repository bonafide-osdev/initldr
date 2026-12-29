;                ---- enter.s ----
;  this source code (making up part of initldr)
;  is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
;  this code is covered by the BGL (BFOS Global License)

segment .text

; void enter_kernel(pointer pd, pointer stack, pointer start,
;	struct initldr_s *info): switch paging on, and start the kernel, with
; info in ebx. (This has to be in the page that migrate_system maps)
align 64
global enter_kernel
enter_kernel:
	mov eax, [esp + 4]
	mov edx, [esp + 8]
	mov ecx, [esp + 12]
	mov ebx, [esp + 16]
	mov cr3, eax
	mov eax, cr0
	or eax, 0x80000000
	mov cr0, eax
	mov esp, edx
	jmp ecx
