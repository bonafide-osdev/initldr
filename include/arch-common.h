//              ---- arch-common.h ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// The same for all the machines that initldr is for: it's a 32-bit program on each
// of them. Each one's own header has first said what a pointer (an address in the
// kernel) is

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
// These have addresses as the kernel sees them, so they're as big as its are
struct mb_cpu_s {
	pointer id; // its apic's
	pointer flags; // cpuid flags
	pointer stack; // the top of the stack that initldr starts it with
	unsigned char boot; // != 0 means boot processor, == 0 means ap (ie !boot)
};

struct mod_s {
	pointer module_start;
	pointer module_end;
	pointer name; // (of a string)
};

struct initldr_s {
	pointer phys_stack; // (see mm.h)
	pointer phys_ref;
	pointer kpgdir; // the page directory
	unsigned int cpuc;
	pointer cpus; // (of cpuc struct mb_cpu_s)
	unsigned int modc;
	pointer mods; // of modc struct mod_s (the kernel isn't one of these)
	pointer apic; // 0 if there isn't one
	pointer ioapic;
	unsigned char irq_redirect[16]; // which pin of the ioapic each irq is on
};

// What's in the module called "screen", if GRUB has set a graphics mode. (lib's video/screen.h has it too, for programs)
struct screen_info {
	unsigned int size; // of this
	unsigned int address_low; // where the screen's memory is
	unsigned int address_high;
	unsigned int pitch; // how many bytes each row has
	unsigned int width;
	unsigned int height;
	unsigned int bits; // how many each pixel has
	unsigned char red_at, red_bits; // where red is in a pixel, and how many bits it has
	unsigned char green_at, green_bits;
	unsigned char blue_at, blue_bits;
	unsigned char pad[2];
};

void *memcpy(void *to, const void *from, unsigned int n);
void *memset(void *s, int c, unsigned int n);
