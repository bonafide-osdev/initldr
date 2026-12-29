//              ---- mm.h ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// Physical memory, a page at a time (it stops if there's none left)
unsigned int phys_alloc(void);

// Map what the kernel uses to manage it:
//  PHYS_REF: how many references there are to each page (an unsigned int each)
//  PHYS_STACK: the free ones (a pointer each), from stackp() on
void init_phys_map(void);
pointer stackp(void);

#define PRESENT 1
#define WRITABLE 2
#define USER_MODE 4
#define PAGE_MASK 0xFFFFF000

// Map a page in the page tables that are being made for the kernel (paging isn't
// on yet). 0 if something is mapped there already
int paging_map(pointer virt, pointer phys, unsigned int mode);

// The same for a whole page table, for all of the addresses that one has
#define TABLE_ENTRIES (PAGE_SIZE / sizeof(pointer))
int paging_map_table(pointer virt, unsigned int table);

// Switch paging on, and start the kernel (it's in a page of its own)
void enter_kernel(pointer pd, pointer stack, pointer start, struct initldr_s *info) __attribute__((noreturn));

// Say what's in it
void print_pd(void);
