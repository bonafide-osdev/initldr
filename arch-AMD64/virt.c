//              ---- virt.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

// Page tables have 4 levels here. Each has 512 entries, and is for 9 bits of the
// address: this is where a level's (1: the page tables) start
#define LEVELS 4
#define SHIFT(level) (12 + 9 * ((level) - 1))
#define INDEX(virt, level) ((unsigned int)((virt) >> SHIFT(level)) % TABLE_ENTRIES)

static pointer *kernel_pd = 0; // the top level's

static pointer *table_at(pointer entry){
	return (pointer *)((unsigned int)entry & PAGE_MASK); // (they're all below 4 gig)
}

int paging_init(void){
	kernel_pd = (pointer *)phys_alloc();
	system.pd = (unsigned int)kernel_pd;
	memset(kernel_pd, 0, PAGE_SIZE); // not present
	kernel_pd[INDEX(PAGE_TABLES, LEVELS)] = system.pd | PRESENT | WRITABLE; // self-referenced (so we can edit pagetables)
	return 1;
}

// The entry for an address in the level's table. This makes the tables above it
// if they aren't there
static pointer *get_entry(pointer virt, unsigned int level){
	pointer *table = kernel_pd;
	for(unsigned int l = LEVELS; l > level; l--){
		pointer *entry = &table[INDEX(virt, l)];
		if(!(*entry & PRESENT)){
			unsigned int new = phys_alloc();
			memset((void *)new, 0, PAGE_SIZE);
			*entry = new | PRESENT | WRITABLE;
		}
		table = table_at(*entry);
	}
	return &table[INDEX(virt, level)];
}

// The processor only takes addresses where the top bits are all the same
static int is_void(pointer virt){
	unsigned int top = virt >> 47;
	if(top != 0 && top != 0x1FFFF){
		debug_printf("ERROR: virtual address " PTR_FMT " is VOID\n", PTR_ARG(virt));
		return 1;
	}
	return 0;
}

int paging_map_table(pointer virt, unsigned int table){
	if(is_void(virt)){
		return 0;
	}
	pointer *entry = get_entry(virt, 2);
	if(*entry & PRESENT){
		debug_printf("ERROR: cannot remap page tables in this mode\n");
		return 0;
	}
	*entry = table | PRESENT | WRITABLE;
	return 1;
}

int paging_map(pointer virt, pointer phys, unsigned int mode){
	if(is_void(virt)){
		return 0;
	}
	if(!(mode & PRESENT)){
		debug_printf("paging_map: mapping page without setting PRESENT bit!!!!!\n virt=" PTR_FMT ",phys=" PTR_FMT "\n", PTR_ARG(virt), PTR_ARG(phys));
	}
	pointer *entry = get_entry(virt, 1);
	if(*entry & PRESENT){
		debug_printf("ERROR: cannot remap pages in this mode\n");
		return 0;
	}
	*entry = phys | mode; // map in the new page
	return 1;
}

static void print_table(const pointer *table, unsigned int level){
	static const char *const names[LEVELS] = { "pt", " pd", "  pdp", "   kernel_pd" };
	for(unsigned int i = 0; i < TABLE_ENTRIES; i++){
		if(!(table[i] & PRESENT)){
			continue;
		}
		if(level == LEVELS && (i == INDEX(PAGE_TABLES, LEVELS) || i == INDEX(PHYS_REF, LEVELS) || i == INDEX(PHYS_STACK, LEVELS))){
			continue; // (that's this, and all of memory)
		}
		debug_printf("%s[%i] = " PTR_FMT "\n", names[level - 1], i, PTR_ARG(table[i]));
		if(level > 1){
			print_table(table_at(table[i]), level - 1);
		}
	}
}

void print_pd(void){
	print_table(kernel_pd, LEVELS);
}
