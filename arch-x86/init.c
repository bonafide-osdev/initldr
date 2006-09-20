//              ---- init.c ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

struct system_s system;

int early_init(void){
	system.phys_start = 0x100000;
	system.apic = 0x0; // none atm
	system.ioapic = 0x0; // none atm
	system.cpus = cpus;
	system.cpu_c = 0; // no cpus detected yet
	system.pd = 0x0; // none atm
	init_multiboot();
	cpuid_init();
	if(!phys_init() || !paging_init()){
		return 0;
	}
	if(apic_init()){ // (without one, there's only this processor)
		init_aps();
	}
	return 1;
}
