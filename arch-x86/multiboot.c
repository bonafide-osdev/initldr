//              ---- multiboot.c ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

struct multiboot_s *mb_info;

void init_multiboot(void){
	if(!(mb_info->flags & (1 << 3))){
		mb_info->module_count = 0; // (it doesn't say)
	}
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

static unsigned int kmod; // which module the kernel is
static struct kernel_header kh;
static struct initldr_s *mbsys; // what the kernel's told (see arch-x86.h)

int load_kernel(void){
	module_t *mod = mb_info->modules;
	unsigned int i, page;
	for(i = 0; i < mb_info->module_count; i++){
		if(mod[i].module_end - mod[i].module_start >= sizeof(struct kernel_header) &&
		   *(unsigned int *)mod[i].module_start == KERNEL_MAGIC){
			break;
		}
	}
	if(i >= mb_info->module_count){
		debug_printf("Error: Kernel not found\n");
		return 0;
	}
	kmod = i;
	kh = *(struct kernel_header *)mod[i].module_start;
	unsigned int size = kh.edata - kh.start;
	if(kh.start % PAGE_SIZE != 0 || size > mod[i].module_end - mod[i].module_start){
		debug_printf("Error: The kernel isn't all there\n");
		return 0;
	}
	debug_printf("mapping 0x%x -> 0x%x\n", mod[i].module_start, kh.start);
	for(page = 0; page < size; page += PAGE_SIZE){
		paging_map(kh.start + page, mod[i].module_start + page, PRESENT | WRITABLE);
	}
	// Its bss starts in what's left of the last page. (Modules start on pages of
	// their own, so nothing else is there)
	memset((void *)(mod[i].module_start + size), 0, page - size);
	for(; kh.start + page < kh.end; page += PAGE_SIZE){
		unsigned int bss = phys_alloc();
		memset((void *)bss, 0, PAGE_SIZE);
		paging_map(kh.start + page, bss, PRESENT | WRITABLE);
	}
	return 1;
}

// A page for the kernel to read. It's mapped where it is (1:1), until the kernel
// doesn't need it any more
static void *info_page(void){
	unsigned int page = phys_alloc();
	memset((void *)page, 0, PAGE_SIZE);
	paging_map(page, page, PRESENT | WRITABLE);
	return (void *)page;
}

void migrate_system(void){
	mbsys = info_page();
	mbsys->cpus = info_page();
	mbsys->mods = info_page();
	char *names = info_page(); // a place to put the friggin module names (stops copying if their lengths add up to 4096)
	unsigned int i, used = 0;

	// copy some variables over now
	mbsys->phys_ref = PHYS_REF;
	mbsys->kpgdir = system.pd;
	mbsys->apic = system.apic;
	mbsys->ioapic = system.ioapic;
	memcpy(mbsys->irq_redirect, irq_redirect, sizeof(mbsys->irq_redirect));
	if(system.cpu_c == 0){ // (nothing said there is one)
		system.cpus[0].boot = 1;
		system.cpu_c = 1;
	}
	mbsys->cpuc = system.cpu_c;
	for(i = 0; i < mbsys->cpuc; i++){
		unsigned int stack = KERNEL_STACKS + i * PAGE_SIZE;
		paging_map(stack, phys_alloc(), PRESENT | WRITABLE);
		mbsys->cpus[i].id = system.cpus[i].id;
		mbsys->cpus[i].flags = system.cpus[i].cpuflag;
		mbsys->cpus[i].stack = stack + PAGE_SIZE;
		mbsys->cpus[i].boot = system.cpus[i].boot;
	}

	// The modules, without the kernel
	for(i = 0; i < mb_info->module_count && mbsys->modc < PAGE_SIZE / sizeof(struct mod_s); i++){
		if(i == kmod){
			continue;
		}
		struct mod_s *mod = &mbsys->mods[mbsys->modc++];
		mod->module_start = mb_info->modules[i].module_start;
		mod->module_end = mb_info->modules[i].module_end;
		mod->name = &names[used];
		for(const char *c = mb_info->modules[i].name; *c != '\0' && used < PAGE_SIZE - 1; c++){
			names[used++] = *c;
		}
		if(used < PAGE_SIZE - 1){
			used++; // (the '\0'. The last one is always there)
		}
	}

	// enter_kernel is running when paging starts. (It isn't writable, so that the
	// kernel can tell it from the info pages: it can free those, but not this,
	// as the other processors are still in here)
	unsigned int code = (unsigned int)enter_kernel & PAGE_MASK;
	paging_map(code, code, PRESENT);

	// (nothing's allocated after this)
	mbsys->phys_stack = stackp();
}

void call_kernel(void){
	unsigned int i = 0;
	while(i < mbsys->cpuc - 1 && !mbsys->cpus[i].boot){
		i++;
	}
	debug_printf("entering the kernel @ 0x%x (kernel base = 0x%x) with stack = 0x%x, mbsys = 0x%x\n",
		kh.startbp, kh.start, mbsys->cpus[i].stack, (unsigned int)mbsys);
	enter_kernel(mbsys->kpgdir, mbsys->cpus[i].stack, kh.startbp, mbsys);
}
