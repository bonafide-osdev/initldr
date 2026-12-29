//              ---- virt.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

static unsigned int *kernel_pd = 0;

int paging_init(void){
	kernel_pd = (unsigned int *)phys_alloc();
	system.pd = (unsigned int)kernel_pd;

	for(int i = 0; i < 1023; i++){
		kernel_pd[i] = 0x0; // not present
	}
	kernel_pd[1023] = (unsigned int)kernel_pd | PRESENT | WRITABLE; // self-referenced (so we can edit pagetables)

	// (the first page isn't mapped: this will error nicely for NULL pointers)
	return 1;
}

int paging_map_table(pointer virt, unsigned int table){
	unsigned int idx_dir = virt / 0x400000;
	if(kernel_pd[idx_dir] & PRESENT){
		debug_printf("ERROR: cannot remap page tables in this mode\n");
		return 0;
	}
	kernel_pd[idx_dir] = table | PRESENT | WRITABLE;
	return 1;
}

int paging_map(pointer virt, pointer phys, unsigned int mode){
	unsigned int idx_dir = virt / 0x400000;
	unsigned int idx_table = (virt % 0x400000) / 0x1000;
	
	if(!(mode & PRESENT)){
		debug_printf("paging_map: mapping page without setting PRESENT bit!!!!!\n virt=0x%x,phys=0x%x\n",virt,phys);
	}
	
	unsigned int *page_table;
	
	if(!(kernel_pd[idx_dir] & PRESENT)){
		page_table = (unsigned int *)phys_alloc();
		for(int i = 0; i < 1024; i++){
			page_table[i] = 0x0;
		}
		kernel_pd[idx_dir] = (unsigned int)page_table | PRESENT | WRITABLE;
	}else{
		page_table = (unsigned int *)(kernel_pd[idx_dir] & PAGE_MASK);
	}
	
	if(page_table[idx_table] & PRESENT){
		debug_printf("ERROR: cannot remap pages in this mode\n");
		return 0;
	}
	
	page_table[idx_table] = phys | mode; // map in the new page
	return 1;
}

void print_pd(void){
	for(int i = 0; i < 1021; i++){ // (the last ones are it and init_phys_map's: that's all of memory)
		if(!(kernel_pd[i] & PRESENT)){
			continue;
		}
		debug_printf("kernel_pd[%i] = 0x%x\n", i, kernel_pd[i]);
		unsigned int *page_table = (unsigned int *)(kernel_pd[i] & PAGE_MASK);
		for(int j = 0; j < 1024; j++){
			if(page_table[j] & PRESENT){
				debug_printf("pt[%i] = 0x%x\n", j, page_table[j]);
			}
		}
	}
}
