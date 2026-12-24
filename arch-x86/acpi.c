//              ---- acpi.c ----
// this source code (making up part of initldr)
// is copyright 2008 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// What ACPI says about the processors and interrupts, which is one table (the MADT). It has all
// the cores, where the older one (see apic.c) often only has the first of each chip, if it's there
// at all. Paging isn't on yet, so an address is just that

#include "all.h"
#include "arch-all.h"

struct rsdp {
	char signature[8]; // "RSD PTR "
	unsigned char checksum; // (all 20 bytes add up to 0)
	char oem[6];
	unsigned char revision; // the rest is only there from 2 on
	unsigned int rsdt;
	unsigned int length;
	unsigned int xsdt, xsdt_high;
} __attribute__((packed));
#define RSDP_SIZE 20 // (without the rest)

struct table {
	char signature[4];
	unsigned int length; // with this
	unsigned char revision;
	unsigned char checksum;
	char oem[6];
	char oem_table[8];
	unsigned int oem_revision;
	unsigned int creator;
	unsigned int creator_revision;
} __attribute__((packed));

struct madt {
	struct table table;
	unsigned int apic;
	unsigned int flags;
} __attribute__((packed));

struct madt_entry {
	unsigned char type;
	unsigned char length; // with this
	union {
		struct {
			unsigned char acpi_id;
			unsigned char apic_id;
			unsigned int flags;
		} __attribute__((packed)) cpu; // 0
		struct {
			unsigned char id;
			unsigned char reserved;
			unsigned int addr;
			unsigned int first; // the number of its first pin, of all of them
		} __attribute__((packed)) ioapic; // 1
		struct {
			unsigned char bus;
			unsigned char irq;
			unsigned int pin;
			unsigned short flags;
		} __attribute__((packed)) irq; // 2: an irq that isn't on the pin with its number
	} u;
} __attribute__((packed));

#define CPU_ENABLED 1

static int __attribute__((section("init"))) same(const char *a, const char *b, unsigned int n){
	for(unsigned int i = 0; i < n; i++){
		if(a[i] != b[i]) return 0;
	}
	return 1;
}

static int __attribute__((section("init"))) adds_up(const void *data, unsigned int n){
	unsigned char sum = 0;
	for(unsigned int i = 0; i < n; i++){
		sum += ((const unsigned char *)data)[i];
	}
	return sum == 0;
}

static const struct rsdp __attribute__((section("init"))) *find_rsdp(unsigned int base, unsigned int limit){
	for(unsigned int at = base; at + sizeof(struct rsdp) <= limit; at += 16){
		const struct rsdp *r = (const struct rsdp *)at;
		if(same(r->signature, "RSD PTR ", 8) && adds_up(r, RSDP_SIZE)){
			return r;
		}
	}
	return 0;
}

// The MADT, from a list of tables, whose addresses are this many bytes each
static const struct madt __attribute__((section("init"))) *find_madt(unsigned int addr, const char *signature, unsigned int size){
	const struct table *list = (const struct table *)addr;
	if(addr == 0 || !same(list->signature, signature, 4) || list->length < sizeof(*list) || !adds_up(list, list->length)){
		return 0;
	}
	for(unsigned int at = sizeof(*list); at + size <= list->length; at += size){
		const unsigned int *entry = (const unsigned int *)(addr + at);
		if(entry[0] == 0 || (size == 8 && entry[1] != 0)){ // (it's past 4GB)
			continue;
		}
		const struct table *t = (const struct table *)entry[0];
		if(same(t->signature, "APIC", 4) && t->length >= sizeof(struct madt) && adds_up(t, t->length)){
			return (const struct madt *)t;
		}
	}
	return 0;
}

// The next entry after this one (NULL: the first), or NULL
static const struct madt_entry __attribute__((section("init"))) *next_entry(const struct madt *m, const struct madt_entry *e){
	static const unsigned char sizes[] = { 8, 12, 10 };
	unsigned int at = (e == 0) ? (unsigned int)m + sizeof(*m) : (unsigned int)e + e->length;
	const unsigned int end = (unsigned int)m + m->table.length;
	const struct madt_entry *next = (const struct madt_entry *)at;
	if(at + 2 > end || next->length < 2 || at + next->length > end){
		return 0;
	}
	if(next->type < sizeof(sizes) && next->length < sizes[next->type]){
		return 0; // (it's wrong, so the rest could be anything)
	}
	return next;
}

const struct madt __attribute__((section("init"))) *acpi_find(void){
	// (the first KB of the BIOS's own memory, which it says the segment of, or its ROM)
	unsigned short *volatile segment = (unsigned short *)0x40E; // (or gcc says that nothing can be there)
	const unsigned int ebda = *segment * 16;
	const struct rsdp *r = (ebda >= 0x80000 && ebda < 0xA0000) ? find_rsdp(ebda, ebda + 1024) : 0;
	if(r == 0){
		r = find_rsdp(0xE0000, 0x100000);
	}
	if(r == 0){
		return 0;
	}
	const struct madt *m = find_madt(r->rsdt, "RSDT", 4);
	if(m == 0 && r->revision >= 2 && r->xsdt_high == 0){
		m = find_madt(r->xsdt, "XSDT", 8);
	}
	// It's no good without the ioapic that the irqs are on
	for(const struct madt_entry *e = 0; m != 0 && (e = next_entry(m, e)) != 0;){
		if(e->type == 1 && e->u.ioapic.first == 0){
			return m;
		}
	}
	return 0;
}

unsigned int __attribute__((section("init"))) acpi_apic(const struct madt *m){
	return m->apic;
}

static void __attribute__((section("init"))) add_cpu(unsigned int id, int boot){
	if(system.cpu_c == MAX_CPUS){
		debug_printf("CPU with apic_id %x is one too many\n", id);
		return;
	}
	debug_printf("CPU%i: apic_id %x%s\n", system.cpu_c, id, boot ? " (this one)" : "");
	cpus[system.cpu_c].id = id;
	cpus[system.cpu_c].cpuflag = cpuid_get_flags(); // (they're all the same)
	cpus[system.cpu_c].boot = boot;
	system.cpu_c++;
}

void __attribute__((section("init"))) acpi_setup_devs(const struct madt *m){
	const struct madt_entry *e;
	const unsigned int me = apic_cpu_id();
	unsigned int pins = 0;
	system.apic = m->apic;
	add_cpu(me, 1); // (first, so there's always room for it)
	for(e = 0; (e = next_entry(m, e)) != 0;){
		if(e->type == 0 && (e->u.cpu.flags & CPU_ENABLED) && e->u.cpu.apic_id != me){
			add_cpu(e->u.cpu.apic_id, 0);
		}else if(e->type == 1 && e->u.ioapic.first == 0){
			volatile unsigned int *ioapic = (volatile unsigned int *)e->u.ioapic.addr;
			system.ioapic = e->u.ioapic.addr;
			ioapic[0] = 1; // (its version)
			pins = ((ioapic[4] >> 16) & 0xff) + 1;
			debug_printf("IOAPIC: id %i addr 0x%x, %i pins\n", e->u.ioapic.id, system.ioapic, pins);
		}
	}
	for(unsigned int i = 0; i < 16; i++) irq_redirect[i] = i;
	for(e = 0; (e = next_entry(m, e)) != 0;){
		if(e->type == 2 && e->u.irq.bus == 0 && e->u.irq.irq < 16 && e->u.irq.pin < pins){
			irq_redirect[e->u.irq.irq] = e->u.irq.pin;
			debug_printf("remapping %i to %i\n", e->u.irq.irq, e->u.irq.pin);
		}
	}
}
