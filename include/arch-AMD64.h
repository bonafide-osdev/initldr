//              ---- arch-AMD64.h ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// initldr isn't a 64-bit program, but the kernel is. (It's aligned like it is there)
typedef unsigned long long __attribute__((aligned(8))) pointer;
// To print one
#define PTR_FMT "0x%x:0x%x"
#define PTR_ARG(p) (unsigned int)((p) >> 32), (unsigned int)(p)

#include "arch-common.h"

// What a kernel for it starts with
#define KERNEL_MAGIC 0x64646464141110D7ull

// Where the stacks are mapped, a page for each processor
#define KERNEL_STACKS 0xFE400000ull

// Where the kernel finds what's known about physical memory (see mm.h)
#define PHYS_REF 0xFFFF800000000000ull
#define PHYS_STACK 0xFFFFF00000000000ull
// How many page tables those need, for 4 gig (initldr can't get to any more)
#define REF_TABLES 2
#define STACK_TABLES 4
