;                ---- test.s ----
;  this source code (making up part of initldr)
;  is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
;  this code is covered by the BGL (BFOS Global License)

; A kernel to test initldr with, until there's a real one for AMD64. It checks what
; it's been given, and says so on port 0xE9.

bits 64
org 0xFFFFC00000000000

%define PHYS_STACK_END (0xFFFFF00000000000 + 4 * 512 * 4096)

header:
	dq 0x64646464141110D7
	dq header
	dq header
	dq edata
	dq end
	dq start
	dq 0 ; (initldr doesn't start the other processors in the kernel yet)

start:
	lea rsi, [rel msg_hello] ; (the stack's there if this returns)
	call print

	; Its bss is there, and it's all 0
	lea rdi, [rel edata]
	mov rcx, end - edata
	xor eax, eax
	repe scasb
	lea rsi, [rel msg_bss]
	jne fail
	mov qword [rel end - 8], rsp

	; Each page on the stack of free ones is one, only once: use its count
	mov rsi, [rbx] ; phys_stack
	mov rdi, [rbx + 8] ; phys_ref
	mov r9, PHYS_STACK_END
	xor r8d, r8d
.page:
	cmp rsi, r9
	jae .pages_done
	lodsq
	test eax, 0xFFF
	jnz .bad_page
	shr rax, 12
	jz .bad_page
	cmp dword [rdi + rax * 4], 0
	jne .bad_page
	mov dword [rdi + rax * 4], 1
	inc r8
	jmp .page
.bad_page:
	lea rsi, [rel msg_bad_page]
	jmp fail
.pages_done:
	mov rax, r8
	call print_number
	lea rsi, [rel msg_pages]
	call print

	; This is running on a page that's in use, and so are the page tables (which
	; are their own last one)
	mov rax, 0xFFFFFFFFFFFFFFF8
	mov rax, [rax]
	and rax, ~0xFFF
	mov rcx, cr3
	cmp rax, rcx
	lea rsi, [rel msg_tables]
	jne fail
	cmp rcx, [rbx + 16] ; kpgdir
	jne fail
	shr rax, 12
	cmp dword [rdi + rax * 4], 1
	jne fail

	mov eax, [rbx + 24] ; cpuc
	call print_number
	lea rsi, [rel msg_cpus]
	call print

	; The modules
	mov r10d, [rbx + 40] ; modc
	mov r11, [rbx + 48] ; mods
.module:
	test r10d, r10d
	jz .done
	mov rsi, [r11 + 16]
	call print
	lea rsi, [rel msg_module]
	call print
	add r11, 24
	dec r10d
	jmp .module
.done:
	lea rsi, [rel msg_done]
	jmp stop
fail:
	call print
	lea rsi, [rel msg_failed]
stop:
	call print
.halt:
	cli
	hlt
	jmp .halt

; print the string at rsi
print:
	lodsb
	test al, al
	jz .done
	out 0xE9, al
	jmp print
.done:
	ret

; print rax, in decimal
print_number:
	mov ecx, 10
	xor edx, edx
	div rcx
	push rdx
	test rax, rax
	jz .last
	call print_number
.last:
	pop rax
	add al, '0'
	out 0xE9, al
	ret

msg_hello: db "TEST: this is 64-bit", 10, 0
msg_pages: db " pages free", 10, 0
msg_cpus: db " processors", 10, 0
msg_module: db " is a module", 10, 0
msg_done: db "TEST: OK", 10, 0
msg_bss: db "the bss isn't clear", 0
msg_bad_page: db "a page that isn't free is on the stack", 0
msg_tables: db "the page tables are wrong", 0
msg_failed: db ": FAILED", 10, 0

edata:
absolute edata
	resb 10000
end:
