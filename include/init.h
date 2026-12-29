//              ---- init.h ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// this is where asm turns to C
void entry(void); // boot processor
void smp_entry(void); // application processor

void halt(void) __attribute__((noreturn));

// the main organiser of the startup
int main(void);

// make sure the kernel will be mapped in (0 if it can't be)
int load_kernel(void);
// make sure the system is ready: collect what the kernel has to know
void migrate_system(void);
// im outta here, kernel time
void call_kernel(void) __attribute__((noreturn));
// the same for the application processors (once kernel_ready is set)
void smp_call_kernel(void) __attribute__((noreturn));
