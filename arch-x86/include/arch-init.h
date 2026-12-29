//              ---- arch-init.h ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

struct madt; // (see acpi.c)

void debug_serial(void); // set up the serial port, which what's printed goes to
int early_init(void);
int cpuid_init(void);
int cpuid_check_flag(unsigned int bit);
unsigned int cpuid_get_flags(void); // all of them
int cpuid_is_64bit(void);
int phys_init(void);
int paging_init(void);
int apic_init(void);
int init_ap_apic(void);
const struct madt *acpi_find(void); // what it says about processors and interrupts (NULL: nothing)
unsigned int acpi_apic(const struct madt *m); // the local apic's address
void acpi_setup_devs(const struct madt *m); // (apic_cpu_id has to work)
unsigned int apic_cpu_id(void); // of the one that this runs on
int init_aps(void); // returns how many it started

extern struct cpu_s cpus[MAX_CPUS];
extern unsigned char irq_redirect[16];
extern volatile unsigned int smp_cpu_booted;
extern volatile unsigned int kernel_ready; // the other processors can start in it
extern unsigned int next_kstack; // the stack that a processor starts with
