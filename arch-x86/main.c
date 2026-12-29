//              ---- main.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

static unsigned int kernel_stack1[1024];
unsigned int next_kstack = (unsigned int)&kernel_stack1[1024]; // (start.s uses it)

void halt(void){
	while(1){
		__asm__ volatile("cli; hlt");
	}
}

void entry(void){
	debug_serial();
#ifdef ARCH_AMD64
	debug_printf("BP: Hello, World (AMD64)\n");
	if(!cpuid_is_64bit()){
		debug_printf("YOU FAILED, GET A 64bit CPU\n");
		halt();
	}
#else
	debug_printf("BP: Hello, World\n");
#endif
	if(!early_init()){ // do the basic stuff
		debug_printf("BP: early_init failed\n");
	}else{
		main();
		if(load_kernel()){
			migrate_system();
			print_pd();
			call_kernel();
		}
	}
	halt();
}

void smp_entry(void){
	// (not with printf: only one processor can use that)
	for(const char *c = "AP: Hello, World\n"; *c != '\0'; c++){
		arch_putc(*c);
	}
	init_ap_apic();
	smp_cpu_booted = 1;
	while(!kernel_ready){
		__asm__ volatile("pause");
	}
	smp_call_kernel();
}
