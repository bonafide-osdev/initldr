//              ---- arch-apic.h ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#define MP_FLT_SIGNATURE 0x5f504d5f

#define APIC_ID		0x20	// Local APIC ID Register				[R/W]
#define APIC_VER	0x30	// Local APIC Version Register				[R]
#define APIC_TPR	0x80	// Task Priority Regster				[R/W]
#define APIC_APR	0x90	// Arbitration Priority Register (Not on P4/Xeon)	[R]
#define APIC_PPR	0xA0	// Processor Priority Register				[R]
#define APIC_EOI	0xB0	// EOI Register						[W]
#define APIC_LDR	0xD0	// Logical Destination Register				[R/W]
#define APIC_DFR	0xE0	// Destination Format Register				bits 0-27 [R] , bits 28-31 [R/W]
#define APIC_SIVR	0xF0	// Spurious Interrupt Vector Register			bits 0-8 [R/W] , bits 9-31 [R]
#define APIC_ISR_START	0x100	// In-Service Register					[R]
#define APIC_ISR_END	0x170	// 
#define APIC_TMR_START	0x180	// Trigger Mode Register				[R]
#define APIC_TMR_END	0x1F0	// 
#define APIC_IRR_START	0x200	// Interrupt Request Register				[R]
#define APIC_IRR_END	0x270	// 
#define APIC_ESR	0x280	// Error Status Register				[R]
#define APIC_ICR1	0x300	// Interrupt Command Register 	[0-31]			[R/W]
#define APIC_ICR2	0x310	// Interrupt Command Register	[32-63]			[R/W]
#define APIC_LVT_T	0x320	// LVT Timer Register					[R/W]
#define APIC_LVT_TSR	0x330	// LVT Thermal Sensor Register (P4/Xeon only)		[R/W]
#define APIC_LVT_PMC	0x340	// LVT Performance Monitoring Counters Register (Pent Pro) [R/W]
#define APIC_LINT0	0x350	// LVT LINT0 Register					[R/W]
#define APIC_LINT1	0x360	// LVT LINT1 Register					[R/W]
#define APIC_LVT_ER	0x370	// LVT Error Register					[R/W]
#define APIC_ICR	0x380	// Initial Count Register				[R/W]
#define APIC_CCR	0x390	// Current Count Register				[R]
#define APIC_DCR	0x3E0	// Divide Configuration Register			[R/W]

struct mp_config_table {
	unsigned int signature;       /* "PCMP" */
	unsigned short table_len;     /* length of this structure */
	unsigned char mp_rev;         /* spec supported, 1 for 1.1 or 4 for 1.4 */
	unsigned char checksum;       /* checksum, all bytes add up to zero */
	char oem[8];                  /* oem identification, not null-terminated */
	char product[12];             /* product name, not null-terminated */
	void *oem_table_ptr;          /* addr of oem-defined table, zero if none */
	unsigned short oem_len;       /* length of oem table */
	unsigned short num_entries;   /* number of entries in base table */
	unsigned int apic;            /* address of apic */
	unsigned short ext_len;       /* length of extended section */
	unsigned char ext_checksum;   /* checksum of extended table entries */
};

struct mp_ext_pe
{
	unsigned char type;
	unsigned char apic_id;
	unsigned char apic_version;
	unsigned char cpu_flags;
	unsigned int signature;       /* stepping, model, family, each four bits */
	unsigned int feature_flags;
	unsigned int res1, res2;
};

struct mp_ext_ioapic
{
	unsigned char type;
	unsigned char ioapic_id;
	unsigned char ioapic_version;
	unsigned char ioapic_flags;
	unsigned int *addr;
};

struct mp_ext_bus
{
	unsigned char type;
	unsigned char bus_id;
	char          name[6];
};

struct mp_ext_int
{
	unsigned char type; // type = 3
	unsigned char itype; // interrupt type
	unsigned short flags; // flags , PO and EL
	unsigned char src_bus; // source bus id
	unsigned char src_irq; // source interrupt (from the old bus)
	unsigned char dest_apic; // who it gets sent to 0xFF == all
	unsigned char dest_intin; // which pin it gets sent to on the IO APIC
};

struct mp_flt_struct {
	unsigned int signature;       /* "_MP_" */
	struct mp_config_table *mpc;  /* address of mp configuration table */
	unsigned char mpc_len;        /* length of this structure in 16-byte units */
	unsigned char mp_rev;         /* spec supported, 1 for 1.1 or 4 for 1.4 */
	unsigned char checksum;       /* checksum, all bytes add up to zero */
	unsigned char mp_feature_1;   /* mp system configuration type if no mpc */
	unsigned char mp_feature_2;   /* imcrp */
	unsigned char mp_feature_3, mp_feature_4, mp_feature_5; /* reserved */
};

struct ioapic_route {
	union { struct {
		unsigned int	vector		:  8,
			delivery_mode	:  3,	/* 000: FIXED
						 * 001: lowest prio
						 * 111: ExtINT
						 */
			dest_mode	:  1,	/* 0: physical, 1: logical */
			delivery_status	:  1,
			polarity	:  1,
			irr		:  1,
			trigger		:  1,	/* 0: edge, 1: level */
			mask		:  1,	/* 0: enabled, 1: disabled */
			__reserved_2	: 15;
		} bitfield;
		unsigned int whole;
	} lower;
	union {		struct { unsigned int
					__reserved_1	: 24,
					physical_dest	:  4,
					__reserved_2	:  4;
			} physical;

			struct { unsigned int
					__reserved_1	: 24,
					logical_dest	:  8;
			} logical;
			unsigned int upper;
	} dest;

} __attribute__ ((packed));
