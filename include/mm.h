//              ---- mm.h ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// Physical memory, a page at a time
unsigned int phys_alloc(void);

#define PRESENT 1
#define WRITABLE 2
#define USER_MODE 4
#define PAGE_MASK 0xFFFFF000

// Map a page in the page directory that's being made for the kernel (paging
// isn't on yet). 0 if something is mapped there already
int paging_map(unsigned int virt, unsigned int phys, unsigned int mode);

// Say what's in it
void print_pd(void);
