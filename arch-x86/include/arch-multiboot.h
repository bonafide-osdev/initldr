//              ---- arch-multiboot.h ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

typedef struct module_s {
	unsigned int module_start;
	unsigned int module_end;
	char * name;
	unsigned int loaded;
} module_t;

typedef struct multiboot_s {
	unsigned int flags;
	unsigned int mem_lower;
	unsigned int mem_upper;
	unsigned int boot_device;
	char * cmdline;
	unsigned int module_count;
	module_t * modules;
} multiboot_t;

extern struct multiboot_s * mb_info;

void init_multiboot(void); // make use of the multiboot info
