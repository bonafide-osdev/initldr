//              ---- init.h ----
// this source code (making up part of initldr)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// this is where asm turns to C
void entry(void); // boot processor
void smp_entry(void); // application processor

void halt(void) __attribute__((noreturn));

// the main organiser of the startup
int main(void);

// make sure the kernel will be mapped in
void load_kernel(void);
