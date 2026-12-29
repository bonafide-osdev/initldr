//              ---- arch-multiboot.h ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

typedef struct module_s {
	unsigned int module_start;
	unsigned int module_end;
	char * name;
	unsigned int loaded;
} module_t;

// Some memory, from the BIOS's map
typedef struct mmap_s {
	unsigned int size; // of the rest of this
	unsigned int base_addr_low;
	unsigned int base_addr_high;
	unsigned int length_low;
	unsigned int length_high;
	unsigned int type; // 1: it can be used
} mmap_t;

#define MB_MEM (1 << 0) // multiboot_s's flags: it has mem_lower and mem_upper
#define MB_MODULES (1 << 3) // the modules
#define MB_MMAP (1 << 6) // the map
#define MB_SCREEN (1 << 12) // the screen

#define MB_SCREEN_RGB 1 // screen_type: each pixel has its colour (and it isn't text)

typedef struct multiboot_s {
	unsigned int flags;
	unsigned int mem_lower;
	unsigned int mem_upper;
	unsigned int boot_device;
	char * cmdline;
	unsigned int module_count;
	module_t * modules;
	unsigned int syms[4];
	unsigned int mmap_length; // (in bytes)
	unsigned int mmap;
	unsigned int not_used[9]; // (drives, and what's only for the BIOS)
	unsigned int screen_low; // where the screen's memory is
	unsigned int screen_high;
	unsigned int screen_pitch; // how many bytes each row has
	unsigned int screen_width;
	unsigned int screen_height;
	unsigned char screen_bits; // how many each pixel has
	unsigned char screen_type;
	unsigned char pad[2]; // (multiboot's document doesn't have this, but GRUB does)
	unsigned char screen_colours[6]; // where red is in a pixel and how many bits it has, green, and blue
} multiboot_t;
_Static_assert(__builtin_offsetof(multiboot_t, screen_low) == 88 && __builtin_offsetof(multiboot_t, screen_colours) == 112, "it's where GRUB puts them");

extern struct multiboot_s * mb_info;

void init_multiboot(void); // make use of the multiboot info
