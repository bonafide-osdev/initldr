//              ---- arch-x86.h ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#define PAGE_SIZE 4096
#define MAX_CPUS 16

struct cpu_s {
	unsigned int id; // its apic's
	unsigned int cpuflag; // what cpuid says it has
	unsigned char boot; // is it the one that GRUB started ?
};

struct system_s {
	struct cpu_s *cpus;
	unsigned int cpu_c; // how many of cpus there are
	unsigned int pd;
	unsigned int apic;
	unsigned int ioapic;
};

extern struct system_s system;

// ---- What the kernel's told (MM has these in x86-multiboot.h) ----
struct mb_cpu_s {
	unsigned int id; // its apic's
	unsigned int flags; // cpuid flags
	unsigned int stack; // the top of the stack that initldr starts it with
	unsigned char boot; // != 0 means boot processor, == 0 means ap (ie !boot)
};

struct mod_s {
	unsigned int module_start;
	unsigned int module_end;
	char * name;
};

struct initldr_s {
	unsigned int phys_stack; // (see mm.h)
	unsigned int phys_ref;
	unsigned int kpgdir; // the page directory
	unsigned int cpuc;
	struct mb_cpu_s *cpus;
	unsigned int modc;
	struct mod_s *mods; // (the kernel isn't one of these)
	unsigned int apic; // 0 if there isn't one
	unsigned int ioapic;
	unsigned char irq_redirect[16]; // which pin of the ioapic each irq is on
};

// Where the stacks are mapped, a page for each processor
#define KERNEL_STACKS 0xFE400000

void enter_kernel(unsigned int pd, unsigned int stack, unsigned int start, struct initldr_s *info) __attribute__((noreturn));

void *memcpy(void *to, const void *from, unsigned int n);
void *memset(void *s, int c, unsigned int n);
