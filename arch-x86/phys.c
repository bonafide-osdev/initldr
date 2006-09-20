//              ---- phys.c ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

static unsigned int boot_phys[1024 * 17]; // 16 pages of boot memory (extra page for alignment)
static unsigned short boot_physb; // bitmap for afore-mentioned pages
static unsigned int boot_first;

int phys_init(void){
	boot_first = ((unsigned int)boot_phys + 4095) / 4096 * 4096;
	boot_physb = 0;
	return 1;
}

unsigned int phys_alloc(void){
	int t = 0;
	if(boot_physb != 0xFFFF){
		while(boot_physb & (1 << (t))){
			t++;
		}
		boot_physb |= (1 << t);
		return (t * 4096 + boot_first);
	}
	debug_printf("WARNING: out of boot memory INCREASE boot_phys and boot_physb\n");
	halt();
}
