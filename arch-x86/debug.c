//              ---- debug.c ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

void arch_putc(unsigned char c){
	outportb(0xe9, c);
}
