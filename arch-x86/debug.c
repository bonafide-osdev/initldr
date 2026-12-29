//              ---- debug.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

#define SERIAL_PORT 0x3F8 // COM1

void debug_serial(void){
	outportb(SERIAL_PORT + 1, 0); // Turn off interrupts
	outportb(SERIAL_PORT + 3, 0x80); // SET DLAB ON
	outportb(SERIAL_PORT + 0, 0x01); // 115,200 BPS, as GRUB's menu is (Divisor Latch Low Byte)
	outportb(SERIAL_PORT + 1, 0x00); // (Divisor Latch High Byte)
	outportb(SERIAL_PORT + 3, 0x03); // 8 Bits, No Parity, 1 Stop Bit
	outportb(SERIAL_PORT + 2, 0xC7); // FIFO Control Register
	outportb(SERIAL_PORT + 4, 0x0B); // Turn on DTR, RTS, and OUT2
}

// (nothing happens if there isn't one)
static void serial_out(unsigned char c){
	// Wait for there to be room
	unsigned int i = 0;
	while(!(inportb(SERIAL_PORT + 5) & 0x20) && i < 1000000){
		__asm__ volatile("pause");
		i++;
	}
	if(i < 1000000){
		outportb(SERIAL_PORT, c);
	}
}

void arch_putc(unsigned char c){
	outportb(0xe9, c);
	serial_out(c);
	if(c == '\n') serial_out('\r');
}
