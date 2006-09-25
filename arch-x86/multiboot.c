//              ---- multiboot.c ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

struct multiboot_s *mb_info;

void init_multiboot(void){
	system.phys_stop = system.phys_start + mb_info->mem_upper * 1024; // (it's in KB, from the first meg)
	if(!(mb_info->flags & (1 << 3))){
		mb_info->module_count = 0; // (it doesn't say)
	}
	if(mb_info->module_count <= 2){
		system.modules_start = system.modules_stop = 0x0;
		return;
	}
	system.modules_start = mb_info->modules[2].module_start;
	system.modules_stop = mb_info->modules[mb_info->module_count - 1].module_end;
}

#define KERNEL_MAGIC 0x141110D7

// What a kernel for initldr starts with
struct kernel_header {
	unsigned int magic;
	unsigned int header; // where this is
	unsigned int start; // where the kernel starts (all of these are after it's mapped)
	unsigned int edata; // the end of what's in the module
	unsigned int end; // the end of its bss
	unsigned int startbp; // where the boot processor starts
	unsigned int startap; // and the others
};

void load_kernel(void){
	module_t *mod = mb_info->modules;
	unsigned int i;
	for(i = 0; i < mb_info->module_count; i++){
		if(mod[i].module_end - mod[i].module_start >= sizeof(struct kernel_header) &&
		   *(unsigned int *)mod[i].module_start == KERNEL_MAGIC){
			break;
		}
	}
	if(i >= mb_info->module_count){
		debug_printf("Error: Kernel not found\n");
		return;
	}
	struct kernel_header *kh = (struct kernel_header *)mod[i].module_start;
	debug_printf("mapping 0x%x -> 0x%x\n", mod[i].module_start, kh->start);
	unsigned int ppage = mod[i].module_start;
	for(unsigned int vpage = kh->start; vpage < kh->edata && ppage < mod[i].module_end; vpage += PAGE_SIZE){
		paging_map(vpage, ppage, PRESENT | WRITABLE);
		ppage += PAGE_SIZE;
	}
}
