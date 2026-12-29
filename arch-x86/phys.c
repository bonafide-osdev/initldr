//              ---- phys.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

// This makes what the kernel uses to manage physical memory: how many references
// there are to each page (0: it's free), and a stack of the free ones. The
// kernel sees them at PHYS_REF and PHYS_STACK (see init_phys_map), so refpages
// and stackpages are page tables: a page of them is only there if it's needed

#define BOOT_PAGES 16 // (enough until there's memory from add_page)
static unsigned int boot_phys[1024 * (BOOT_PAGES + 1)]; // (extra page for alignment)

static pointer *refpages;
static pointer *stackpages;
static pointer *stackpg; // the page of the stack that its top is in
#define REFS (PAGE_SIZE / sizeof(unsigned int)) // how many counts are in a page
#define STACK_PAGES (STACK_TABLES * TABLE_ENTRIES)
static unsigned int currstackpg; // which one that is
static unsigned int currstackidx; // the last page that was put on it

// Nothing uses the RAM from here (to where the BIOS says that it ends) once the
// kernel's running: what's before it has the BIOS's data, and where the other
// processors start. A driver can ask for it, as some devices can only use memory
// that's low, or need a lot of it together. (It can ask for the first page too: that's
// where the BIOS says what the machine has)
#define LOW_START 0x10000

// The first megabyte has no RAM here, but the screen's memory and the BIOS
#define DEVICES_START 0xA0000
#define DEVICES_END 0x100000

extern char end[]; // (initldr's)

static void clear_page(unsigned int page){
	memset((void *)page, 0, PAGE_SIZE);
}

// Where the count of a page's references is
static unsigned int *ref(unsigned int page){
	unsigned int refpage = page / PAGE_SIZE / REFS;
	if(refpages[refpage] == 0){
		unsigned int new = phys_alloc();
		clear_page(new);
		refpages[refpage] = new | PRESENT | WRITABLE;
	}
	return (unsigned int *)((unsigned int)refpages[refpage] & PAGE_MASK) + (page / PAGE_SIZE) % REFS;
}

unsigned int phys_alloc(void){
	if(currstackidx == TABLE_ENTRIES){
		if(currstackpg >= STACK_PAGES - 1){
			debug_printf("ERROR: out of memory!\n");
			halt();
		}
		currstackpg++;
		currstackidx = 0;
		stackpg = (pointer *)((unsigned int)stackpages[currstackpg] & PAGE_MASK);
	}
	unsigned int page = stackpg[currstackidx++];
	(*ref(page))++;
	return page;
}

// There's a page that can be used
static void add_page(unsigned int page){
	unsigned int refpage = page / PAGE_SIZE / REFS;
	if(refpages[refpage] == 0){
		// Use the page for book-keeping.
		clear_page(page);
		refpages[refpage] = page | PRESENT | WRITABLE;
		*ref(page) = 1;
		return;
	}
	if(currstackidx == 0){
		// This one too
		clear_page(page);
		currstackpg--;
		stackpages[currstackpg] = page | PRESENT | WRITABLE;
		stackpg = (pointer *)page;
		currstackidx = TABLE_ENTRIES;
		*ref(page) = 1;
		return;
	}
	*ref(page) = 0;
	stackpg[--currstackidx] = page;
}

// There's memory from start to stop that can be used, but not what's before bottom.
// How many pages that is
static unsigned int add_memory(unsigned long long start, unsigned long long stop, unsigned int bottom){
	unsigned int pages = 0;
	if(stop > 0x100000000ull){
		stop = 0x100000000ull; // (we can't get to any more)
	}
	if(start < bottom){
		start = bottom;
	}
	start = (start + PAGE_SIZE - 1) & ~(unsigned long long)(PAGE_SIZE - 1);
	for(; start + PAGE_SIZE <= stop; start += PAGE_SIZE){
		add_page(start);
		pages++;
	}
	return pages;
}

// The same for all of it that the BIOS's map has
static unsigned int add_map(unsigned int bottom){
	unsigned int pages = 0;
	const unsigned int stop = mb_info->mmap + mb_info->mmap_length;
	const mmap_t *mm;
	for(unsigned int at = mb_info->mmap; at < stop; at += mm->size + sizeof(mm->size)){
		mm = (const mmap_t *)at;
		unsigned long long base = ((unsigned long long)mm->base_addr_high << 32) | mm->base_addr_low;
		unsigned long long length = ((unsigned long long)mm->length_high << 32) | mm->length_low;
		debug_printf("memory: 0x%x:0x%x, 0x%x:0x%x bytes, is %s\n", mm->base_addr_high, mm->base_addr_low,
			mm->length_high, mm->length_low, (mm->type == 1) ? "free" : "used");
		if(mm->type == 1){
			pages += add_memory(base, base + length, bottom);
		}
	}
	return pages;
}

int phys_init(void){
	/* WARNING NOT PLATFORM INDEPENDANT REPLACE ME NOW!!!! */
	unsigned int i;
	unsigned int mem_bottom = (unsigned int)end;
	for(i = 0; i < mb_info->module_count; i++){
		if(mb_info->modules[i].module_end > mem_bottom){
			mem_bottom = mb_info->modules[i].module_end;
		}
	}
	mem_bottom = (mem_bottom + PAGE_SIZE - 1) & PAGE_MASK;

	unsigned int boot_first = ((unsigned int)boot_phys + PAGE_SIZE - 1) & PAGE_MASK;
	unsigned int boot_end = boot_first + BOOT_PAGES * PAGE_SIZE;
	unsigned int tables_end = boot_first + (REF_TABLES + STACK_TABLES) * PAGE_SIZE;
	refpages = (pointer *)boot_first;
	stackpages = (pointer *)(boot_first + REF_TABLES * PAGE_SIZE);
	for(i = boot_first; i < tables_end; i += PAGE_SIZE){
		clear_page(i);
	}
	currstackpg = STACK_PAGES;
	currstackidx = 0;
	for(i = tables_end; i < boot_end; i += PAGE_SIZE){
		add_page(i);
	}
	for(i = boot_first; i < tables_end; i += PAGE_SIZE){
		*ref(i) = 1;
	}

	// What's there already is in use: the BIOS's memory, initldr and the modules.
	// (Devices' memory, such as the screen's, isn't, and nor is LOW_START's)
	unsigned int low_end = (mb_info->mem_lower * 1024) & PAGE_MASK;
	for(i = 0; i < mem_bottom; i += PAGE_SIZE){
		int can_ask = i == 0 || (i >= LOW_START && i < low_end) || (i >= DEVICES_START && i < DEVICES_END);
		if(!can_ask && (i < boot_first || i >= boot_end)){
			*ref(i) = 1;
		}
	}
	unsigned int pages = 0;
	if(mb_info->flags & MB_MMAP){
		pages = add_map(mem_bottom);
	}else if(mb_info->flags & MB_MEM){ // (that's only until the first hole)
		pages = add_memory(0x100000, (mb_info->mem_upper + 1024) * 1024ull, mem_bottom);
	}
	debug_printf("memory: %i pages are free\n", pages);
	return pages > 0;
}

pointer stackp(void){
	return PHYS_STACK + (currstackpg * TABLE_ENTRIES + currstackidx) * sizeof(pointer);
}

void init_phys_map(void){
	unsigned int i;
	for(i = 0; i < REF_TABLES; i++){
		paging_map_table(PHYS_REF + i * TABLE_ENTRIES * PAGE_SIZE, (unsigned int)refpages + i * PAGE_SIZE);
	}
	for(i = 0; i < STACK_TABLES; i++){
		paging_map_table(PHYS_STACK + i * TABLE_ENTRIES * PAGE_SIZE, (unsigned int)stackpages + i * PAGE_SIZE);
	}
}
