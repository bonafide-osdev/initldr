//              ---- apic.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"
#include "arch-all.h"

static volatile unsigned int *local_apic = 0; // base address of the local apic chip (in physical mem)
static struct mp_flt_struct *mp_config; // stores info about multi-processor stuff
unsigned char irq_redirect[16]; // which pin of the ioapic each irq is on

static inline void apic_write(unsigned int offset,unsigned int value){
	local_apic[offset/4] = value;
}

static inline unsigned int apic_read(unsigned int offset){
	return local_apic[offset/4];
}

static struct mp_flt_struct __attribute__((section("init"))) *apic_probe(unsigned int base,unsigned int limit){ // check for the magical signature
	unsigned int *ptr;

	for (ptr = (unsigned int *) base; (unsigned int) ptr < limit; ptr++) {
		if (*ptr == MP_FLT_SIGNATURE && ptr[1] != 0) { // (and it has a table)
			return (struct mp_flt_struct *)ptr;
		}
	}
	return 0;
}

static unsigned int __attribute__((section("init"))) apic_find(void){ // find the apic's mem address and set local_apic
	// really should be using cpuid to find this but what the hell
	if((mp_config=apic_probe(0xf0000,0x100000))!=0 ||
	   (mp_config=apic_probe(0x9f000,0xa0000))!=0) {
		local_apic = (void *)mp_config->mpc->apic;
		debug_printf("APIC is at 0x%x\n (found with 0x%x->0x%x->apic)\n",(unsigned int)local_apic,(unsigned int)mp_config,(unsigned int)mp_config->mpc);
		return 1;
	}
	return 0;
}

static void __attribute__((section("init"))) apic_config(void){ // setup the apic just how we like it
	apic_write(APIC_SIVR, 0x1ff); // enable the apic and connect to idt entry 0xff

	apic_write(APIC_LINT0, 0xf1); // connect LINT0 to idt entry 0xf1
	
	apic_write(APIC_LINT1, 0xf2); // connect LINT1 to idt entry 0xf2
	
	apic_write(APIC_LVT_ER, 0xf3); // connect error to idt entry 0xf3
}

static unsigned int apic_send_ipi(unsigned char id, unsigned char mode, unsigned char vector){
	int i;
	if(apic_read(APIC_ICR1) & 0x1000){
		debug_printf("ERROR: previous send not complete\n");
	}
	apic_write(APIC_ICR2, (id << 24)); // set the destination
	apic_write(APIC_ICR1, 0x4000 | ((mode & 0xf) << 8) | (vector & 0xff)); // set the data
	i = 0;
	while((apic_read(APIC_ICR1) & 0x1000) && (i < 1000)){ i++; }; // wait for it to finish, give up eventualy tho
	return ((apic_read(APIC_ICR1) & 0x1000) ? 0 : 1); // did it fail (still delivering) or succeed ?
}
struct cpu_s cpus[MAX_CPUS];

static void apic_setup_devs(void){
	int i;
	struct mp_config_table *mpc = (struct mp_config_table *)mp_config->mpc;
	unsigned char *ptr;
	struct mp_ext_pe *mp_pe;
	struct mp_ext_ioapic *mp_ioapic;
	struct mp_ext_bus *mp_bus;
	struct mp_ext_int *mp_extint;
	debug_printf("There is %i entries\n",mp_config->mpc->num_entries);
	ptr = (unsigned char *) ((unsigned int) mpc + sizeof (struct mp_config_table));
	system.apic = mpc->apic;
	
	// Set up the redirection here as well.
	for(i = 0; i < 16; i++) irq_redirect[i] = i;
	// Find the name of the ISA bus.
	int isa_bus = -1;
	for(i = 0; i < mpc->num_entries; i++) {
		switch(*ptr) {
			case 0: ptr += 20; break;
			case 1:
				mp_bus = (struct mp_ext_bus *)ptr;
				if (mp_bus->name[0] == 'I' && mp_bus->name[1] == 'S' &&
				    mp_bus->name[2] == 'A')
						isa_bus = mp_bus->bus_id;
				ptr += 8;
				break;
			default: ptr += 8;
		}
	}

	if (isa_bus == -1)
		debug_printf("Couldn't find ISA bus.\n");
	else
		debug_printf("ISA bus is 0x%x\n", isa_bus);

	ptr = (unsigned char *) ((unsigned int) mpc + sizeof (struct mp_config_table));
	for(i=0;i<mpc->num_entries;i++){
		if(*ptr == 0){ // its a cpu entry
			mp_pe = (struct mp_ext_pe *)ptr;
			if((mp_pe->cpu_flags & 0x01)==1){ // make sure she's really there (0x02 means she's me)
				if(system.cpu_c < MAX_CPUS){
					debug_printf("CPU%i: apic_id %x apic_ver %x cpu_info %x\n", system.cpu_c, mp_pe->apic_id, mp_pe->apic_version, mp_pe->cpu_flags);
					cpus[system.cpu_c].id = mp_pe->apic_id;
					cpus[system.cpu_c].cpuflag = mp_pe->feature_flags;
					cpus[system.cpu_c].boot = (mp_pe->cpu_flags & 0x02) ? 1 : 0;
					system.cpu_c++;
				}
			}
			ptr += 20;
		}else if(*ptr == 1){ // its a BUS
			mp_bus = (struct mp_ext_bus *)ptr;
			debug_printf("BUS: id %i \n", mp_bus->bus_id);
			ptr += 8;
		}else if(*ptr == 2){ // its a IO_APIC
			mp_ioapic = (struct mp_ext_ioapic *)ptr;
			if((mp_ioapic->ioapic_flags & 0x01)==1){
				system.ioapic = (unsigned int)mp_ioapic->addr;
				debug_printf("IOAPIC: id %i ver: %i addr %p\n", mp_ioapic->ioapic_id,mp_ioapic->ioapic_version,(void *)mp_ioapic->addr);
			}
			ptr += 8;
		}else if(*ptr == 3){ // its an IO_INT
			mp_extint = (struct mp_ext_int *)ptr;
			if (mp_extint->src_bus == isa_bus && mp_extint->src_irq < 16){
				irq_redirect[mp_extint->src_irq] = mp_extint->dest_intin;
				debug_printf("remapping %i to %i\n", mp_extint->src_irq, irq_redirect[mp_extint->src_irq]);
			}
			ptr += 8;
		}else if(*ptr == 4){ // its a LOCAL_INT
			debug_printf("LOCAL_INT (%i)\n",*(ptr + 4));
			ptr += 8;
		}else{ // something else
			debug_printf("Unknown!!!!! (%i)\n",*ptr);
			ptr += 8;
		}
	}
}

static void apic_set_timer(void){
	apic_write(APIC_DCR, 0xB); // count at the speed of the bus
	apic_write(APIC_LVT_T, 0x20000 | 0xf0); // connects the timer to 0xf0, again and again
	apic_write(APIC_ICR, 0xFFFFFF); // guess that 2^24-1 = the right timer spacing
}

int apic_init(void){
	// (the BIOS can describe one that the processor doesn't have)
	const struct madt *madt = cpuid_check_flag(9) ? acpi_find() : 0;
	if(madt != 0){
		local_apic = (void *)acpi_apic(madt);
		debug_printf("APIC is at 0x%x (ACPI says so)\n", (unsigned int)local_apic);
	}else if(!cpuid_check_flag(9) || !apic_find()){
		debug_printf("No APIC found so SMP will be broken if we carry on\n");
		return 0;
	}
	// local_apic is now set so we can use apic_read/write
	apic_config(); // setup the apic
	debug_printf("APIC: ready, moving to configure the devices\n");
	// setup the apic devices (CPU's, IOAPIC's, BUS's, etc)
	if(madt != 0){
		acpi_setup_devs(madt);
	}else{
		apic_setup_devs();
	}
	apic_set_timer();
	return 1;
}

unsigned int apic_cpu_id(void){
	return apic_read(APIC_ID) >> 24;
}

int init_ap_apic(void){
	apic_config(); // setup the apic
	return 1;
}

// boot_ap.s: where a processor starts, in real mode. It has to be in the first
// meg. (Below 64KB, as GRUB's multiboot info can be from there on)
extern const unsigned char bootap_start[], bootap_end[];
#define BOOTAP_ADDR 0x8000

volatile unsigned int smp_cpu_booted; // (it sets this when it's running)

// Wait for about this many microseconds (reading this port takes one)
static void delay(unsigned int us){
	while(us--){
		inportb(0x80);
	}
}

static unsigned int wakeup_AP_via_INIT(unsigned char phys_apicid, unsigned int start_eip){
	debug_printf("Asserting INIT\n");
	apic_send_ipi(phys_apicid, 0x5, 0x0); // send out INIT to phys_apicid
	delay(10000);

	// it can miss the first one
	unsigned int sent = 0;
	for(int i = 0; i < 2 && !smp_cpu_booted; i++){
		sent = apic_send_ipi(phys_apicid, 0x6, start_eip >> 12); // send out the startup
		delay(200);
	}
	return sent;
}

static int boot_ap(unsigned int cpu_idx){ // boots the cpu at cpus[cpu_idx]
	memcpy((void *)BOOTAP_ADDR, bootap_start, bootap_end - bootap_start);
	next_kstack = phys_alloc() + PAGE_SIZE;

	smp_cpu_booted = 0;
	wakeup_AP_via_INIT(cpus[cpu_idx].id, BOOTAP_ADDR);
	// wait for it to finish with next_kstack (up to a second)
	for(int i = 0; i < 1000 && !smp_cpu_booted; i++){
		delay(1000);
	}
	// (not before: it says hello itself)
	debug_printf("After Startup\n");
	if(!smp_cpu_booted){
		debug_printf("CPU%i didn't start\n", cpu_idx);
		return 0;
	}
	return 1;
}

int init_aps(void){
	int count = 0;
	if(system.cpu_c <= 1){
		debug_printf("no other processors in this system\n");
		return 0;
	}
	for(unsigned int i = 0; i < system.cpu_c; i++){
		if(!cpus[i].boot){ // (this one is running already)
			count += boot_ap(i);
		}
	}
	return count;
}
