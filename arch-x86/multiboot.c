//              ---- multiboot.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

struct multiboot_s *mb_info;

void init_multiboot(void){
	if(!(mb_info->flags & MB_MODULES)){
		mb_info->module_count = 0; // (it doesn't say)
	}
}

// What a kernel for initldr starts with
struct kernel_header {
	pointer magic;
	pointer header; // where this is
	pointer start; // where the kernel starts (all of these are after it's mapped)
	pointer sdata; // where it starts to have what it can write to
	pointer edata; // the end of what's in the module
	pointer end; // the end of its bss
	pointer startbp; // where the boot processor starts
	pointer startap; // and the others
};

static unsigned int kmod; // which module the kernel is
static struct kernel_header kh;
static struct initldr_s *mbsys; // what the kernel's told (see arch-x86.h)

int load_kernel(void){
	module_t *mod = mb_info->modules;
	unsigned int i, page;
	for(i = 0; i < mb_info->module_count; i++){
		if(mod[i].module_end - mod[i].module_start >= sizeof(struct kernel_header) &&
		   *(pointer *)mod[i].module_start == KERNEL_MAGIC){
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
	debug_printf("mapping 0x%x -> " PTR_FMT "\n", mod[i].module_start, PTR_ARG(kh.start));
	for(page = 0; page < size; page += PAGE_SIZE){
		// (its code comes first, and what it only reads)
		int writable = kh.start + page + PAGE_SIZE > kh.sdata;
		paging_map(kh.start + page, mod[i].module_start + page, PRESENT | (writable ? WRITABLE : 0));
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

// If there's a graphics mode, say what it is. Returns the page that it's in, or 0
static unsigned int describe_screen(void){
	const multiboot_t *mb = mb_info;
	if(!(mb->flags & MB_SCREEN) || mb->screen_type != MB_SCREEN_RGB){
		return 0;
	}
	unsigned int page = phys_alloc();
	memset((void *)page, 0, PAGE_SIZE);
	struct screen_info *s = (struct screen_info *)page;
	*s = (struct screen_info){
		.size = sizeof(*s),
		.address_low = mb->screen_low,
		.address_high = mb->screen_high,
		.pitch = mb->screen_pitch,
		.width = mb->screen_width,
		.height = mb->screen_height,
		.bits = mb->screen_bits,
		.red_at = mb->screen_colours[0], .red_bits = mb->screen_colours[1],
		.green_at = mb->screen_colours[2], .green_bits = mb->screen_colours[3],
		.blue_at = mb->screen_colours[4], .blue_bits = mb->screen_colours[5],
	};
	debug_printf("The screen is %i by %i, with %i bits a pixel, @ 0x%x\n", s->width, s->height, s->bits, s->address_low);
	return page;
}

void migrate_system(void){
	mbsys = info_page();
	struct mb_cpu_s *kcpus = info_page();
	struct mod_s *mods = info_page();
	char *names = info_page(); // a place to put the friggin module names (stops copying if their lengths add up to 4096)
	unsigned int i, used = 0;

	// copy some variables over now
	mbsys->cpus = (unsigned int)kcpus;
	mbsys->mods = (unsigned int)mods;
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
		pointer stack = KERNEL_STACKS + i * PAGE_SIZE;
		paging_map(stack, phys_alloc(), PRESENT | WRITABLE);
		kcpus[i].id = system.cpus[i].id;
		kcpus[i].flags = system.cpus[i].cpuflag;
		kcpus[i].stack = stack + PAGE_SIZE;
		kcpus[i].boot = system.cpus[i].boot;
	}

	// The modules, without the kernel
	for(i = 0; i < mb_info->module_count && mbsys->modc < PAGE_SIZE / sizeof(struct mod_s); i++){
		if(i == kmod){
			continue;
		}
		struct mod_s *mod = &mods[mbsys->modc++];
		mod->module_start = mb_info->modules[i].module_start;
		mod->module_end = mb_info->modules[i].module_end;
		mod->name = (unsigned int)&names[used];
		for(const char *c = mb_info->modules[i].name; *c != '\0' && used < PAGE_SIZE - 1; c++){
			names[used++] = *c;
		}
		if(used < PAGE_SIZE - 1){
			used++; // (the '\0'. The last one is always there)
		}
	}

	// (the x is for loader: it isn't a program)
	static const char screen_name[] = "screen x";
	unsigned int screen = describe_screen();
	if(screen != 0 && mbsys->modc < PAGE_SIZE / sizeof(struct mod_s) && used + sizeof(screen_name) <= PAGE_SIZE){
		struct mod_s *mod = &mods[mbsys->modc++];
		mod->module_start = screen;
		mod->module_end = screen + sizeof(struct screen_info);
		mod->name = (unsigned int)&names[used];
		memcpy(&names[used], screen_name, sizeof(screen_name));
	}

	// enter_kernel is running when paging starts. (It isn't writable, so that the
	// kernel can tell it from the info pages: it can free those, but not this,
	// as the other processors are still in here)
	unsigned int code = (unsigned int)enter_kernel & PAGE_MASK;
	paging_map(code, code, PRESENT);

	// (nothing's allocated after this)
	mbsys->phys_stack = stackp();
}

volatile unsigned int kernel_ready = 0;

void call_kernel(void){
	unsigned int i = 0;
	const struct mb_cpu_s *kcpus = (struct mb_cpu_s *)(unsigned int)mbsys->cpus;
	while(i < mbsys->cpuc - 1 && !kcpus[i].boot){
		i++;
	}
	debug_printf("entering the kernel @ " PTR_FMT " (kernel base = " PTR_FMT ") with stack = " PTR_FMT ", mbsys = 0x%x\n",
		PTR_ARG(kh.startbp), PTR_ARG(kh.start), PTR_ARG(kcpus[i].stack), (unsigned int)mbsys);
	kernel_ready = 1;
	enter_kernel(mbsys->kpgdir, kcpus[i].stack, kh.startbp, mbsys);
}

void smp_call_kernel(void){
	const struct mb_cpu_s *kcpus = (struct mb_cpu_s *)(unsigned int)mbsys->cpus;
	for(unsigned int i = 0; i < mbsys->cpuc && kh.startap != 0; i++){
		if(kcpus[i].id == apic_cpu_id()){
			enter_kernel(mbsys->kpgdir, kcpus[i].stack, kh.startap, mbsys);
		}
	}
	halt(); // (the kernel doesn't want it)
}
