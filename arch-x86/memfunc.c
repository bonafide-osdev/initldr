//              ---- memfunc.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"

// (gcc uses these too)

void *memcpy(void *to, const void *from, unsigned int n){
	void *d = to;
	unsigned int words = n / 4;
	__asm__ volatile("rep movsl" : "+c"(words), "+D"(d), "+S"(from) : : "memory");
	n %= 4;
	__asm__ volatile("rep movsb" : "+c"(n), "+D"(d), "+S"(from) : : "memory");
	return to;
}

void *memset(void *s, int c, unsigned int n){
	void *d = s;
	unsigned int words = n / 4;
	unsigned int fill = (unsigned char)c * 0x01010101u;
	__asm__ volatile("rep stosl" : "+c"(words), "+D"(d) : "a"(fill) : "memory");
	n %= 4;
	__asm__ volatile("rep stosb" : "+c"(n), "+D"(d) : "a"(fill) : "memory");
	return s;
}
