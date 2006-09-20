//              ---- multiboot.c ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

struct multiboot_s *mb_info;

void init_multiboot(void){
	system.phys_stop = system.phys_start + mb_info->mem_upper * 1024; // (it's in KB, from the first meg)
	if(mb_info->module_count <= 2){
		system.modules_start = system.modules_stop = 0x0;
		return;
	}
	system.modules_start = mb_info->modules[2].module_start;
	system.modules_stop = mb_info->modules[mb_info->module_count - 1].module_end;
}
