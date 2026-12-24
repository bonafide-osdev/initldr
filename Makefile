# initldr, svn r1108: GRUB starts it, and it gets the machine ready for the
# kernel. What depends on the machine is in arch-$(ARCH)
# GPREFIX is the prefix of the compiler for that machine
# (x86, or AMD64: that's still a 32-bit program, but it starts a 64-bit kernel, and
# shares what isn't different with x86)
ARCH ?= x86
C_CODE = main.c debug.c $(addprefix arch-x86/, acpi.c apic.c cpuid.c debug.c init.c main.c \
	memfunc.c multiboot.c phys.c) arch-$(ARCH)/virt.c
ASM_CODE = $(addprefix arch-x86/, start.s boot_ap.s) arch-$(ARCH)/enter.s

INSTALL_LIBS =
INSTALL_HEADERS =
INSTALL_BINS = initldr.bin
CFLAGS += -Iinclude -Iarch-x86/include -DARCH_$(ARCH)
CLEAN = initldr.bin initldr.elf initldr.elf.map ldrtest.bin

ifeq ($(ARCH),AMD64)
INSTALL_BINS += ldrtest.bin
endif

all: $(INSTALL_BINS)

include $(BUILD_HELPERS)/Makefile.common

# A flat image: the multiboot header says where GRUB is to load it
initldr.elf: $(ALL_OBJS) arch-x86/link.ld
	@echo Linking $(@)...
	$(Q)$(LD) --oformat elf32-i386 --no-warn-rwx-segments -o $(@) -T arch-x86/link.ld -Map $(@).map $(OBJECTS)

initldr.bin: initldr.elf
	@echo Making $(@)...
	$(Q)$(OBJCOPY) -O binary $(<) $(@)

# A kernel to test it with
ldrtest.bin: arch-$(ARCH)/test.s
	@echo Assembling $(<)...
	$(Q)$(NASM) -f bin -o $(@) $(<)
