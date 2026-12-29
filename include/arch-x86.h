//              ---- arch-x86.h ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

typedef unsigned int pointer;
// To print one
#define PTR_FMT "0x%x"
#define PTR_ARG(p) (p)

#include "arch-common.h"

// What a kernel for it starts with
#define KERNEL_MAGIC 0x141110D7

// Where the stacks are mapped, a page for each processor
#define KERNEL_STACKS 0xFE400000

// Where the kernel finds what's known about physical memory (4 meg of address
// space each: see mm.h)
#define PHYS_REF 0xFF400000
#define PHYS_STACK 0xFF800000
// How many page tables those need, for 4 gig
#define REF_TABLES 1
#define STACK_TABLES 1
