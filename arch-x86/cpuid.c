//              ---- cpuid.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

static unsigned int cpuid_flags = 0;

static unsigned int read_eflags(void){
	unsigned int result;
	__asm__ volatile("pushfl; popl %0" : "=r"(result));
	return result;
}

static void write_eflags(unsigned int u){
	__asm__ volatile("pushl %0; popfl" :: "r"(u) : "cc");
}

// (it has cpuid if the ID flag can be changed)
static int check_cpuid(void){
	unsigned int orig_eflags = read_eflags();
	write_eflags(orig_eflags ^ (1 << 21));
	return (read_eflags() != orig_eflags) ? 1 : 0;
}

// Does the processor have the feature that's this bit ?
int cpuid_check_flag(unsigned int bit){
	return (cpuid_flags >> bit) & 1;
}

unsigned int cpuid_get_flags(void){
	return cpuid_flags;
}

int cpuid_is_64bit(void){
	unsigned int eax = 0x80000000, ebx, ecx, edx;
	if(!check_cpuid()){
		return 0;
	}
	__asm__ volatile("cpuid" : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx));
	if(eax < 0x80000001){
		return 0; // (it doesn't have the one that says)
	}
	eax = 0x80000001;
	__asm__ volatile("cpuid" : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx));
	return (edx >> 29) & 1;
}

// Say which processor this is, and who made it
static void print_name(void){
	unsigned int maker[4] = { 0 }, name[13] = { 0 }; // (text, which ends with a 0)
	unsigned int eax = 0, last = 0x80000000, ebx, ecx, edx;
	__asm__ volatile("cpuid" : "+a"(eax), "=b"(maker[0]), "=c"(maker[2]), "=d"(maker[1]));
	__asm__ volatile("cpuid" : "+a"(last), "=b"(ebx), "=c"(ecx), "=d"(edx));
	if(last >= 0x80000004){ // (it has a name)
		for(unsigned int i = 0; i < 3; i++){
			unsigned int *part = &name[i * 4];
			part[0] = 0x80000002 + i;
			__asm__ volatile("cpuid" : "+a"(part[0]), "=b"(part[1]), "=c"(part[2]), "=d"(part[3]));
		}
	}
	debug_printf("This is initldr (for BFOS) on a(n) '%s' from '%s'\n",
		(name[0] != 0) ? (const char *)name : "unknown processor", (const char *)maker);
}

int cpuid_init(void){
	if(!check_cpuid()){
		return 0;
	}
	unsigned int eax = 1, ebx, ecx;
	__asm__ volatile("cpuid" : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(cpuid_flags));
	print_name();
	debug_printf("cpuid flags: 0x%x\n", cpuid_flags);
	return 1;
}
