//              ---- arch-x86.h ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#define PAGE_SIZE 4096
#define MAX_CPUS 16

struct cpu_s {
	unsigned int id; // its apic's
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

void *memcpy(void *to, const void *from, unsigned int n);
void *memset(void *s, int c, unsigned int n);
