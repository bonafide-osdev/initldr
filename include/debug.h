//              ---- debug.h ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

void printf(char const *string, ...) __attribute__((format(printf, 1, 2)));

#ifdef DEBUG
#define debug_printf(...) do { \
	printf(__VA_ARGS__); \
} while(0)
#else
#define debug_printf(...) do {\
} while(0)
#endif

void arch_putc(unsigned char c);
