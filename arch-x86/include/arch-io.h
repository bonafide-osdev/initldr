//              ---- arch-io.h ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

static inline void outportb(unsigned short port ,unsigned char data) {
	__asm__ volatile("outb %%al, %%dx" :: "d"(port), "a"(data));
}

static inline void outportw(unsigned short port ,unsigned short data) {
	__asm__ volatile("outw %%ax, %%dx" :: "d"(port), "a"(data));
}

static inline void outportl(unsigned short port ,unsigned int data) {
	__asm__ volatile("outl %%eax, %%dx" :: "d"(port), "a"(data));
}

static inline unsigned char inportb(unsigned short port) {
	unsigned char result;
	__asm__ volatile("inb %%dx, %%al" : "=a"(result) : "d"(port));
	return result;
}

static inline unsigned short inportw(unsigned short port) {
	unsigned short result;
	__asm__ volatile("inw %%dx, %%ax" : "=a"(result) : "d"(port));
	return result;
}

static inline unsigned int inportl(unsigned short port) {
	unsigned int result;
	__asm__ volatile("inl %%dx, %%eax" : "=a"(result) : "d"(port));
	return result;
}
