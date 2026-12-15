#include "gdt.h"

/* A GDT descriptor is eight bytes and stores the segment base, limit and
 * access flags in the layout required by the x86 processor. */
struct gdt_entry {
	uint16_t limit_low;
	uint16_t base_low;
	uint8_t base_middle;
	uint8_t access;
	uint8_t granularity;
	uint8_t base_high;
} __attribute__((packed));

struct gdt_pointer {
	uint16_t limit;
	uint32_t base;
} __attribute__((packed));

/* Initialized in place at the physical address defined by linker.ld. */
extern struct gdt_entry kernel_gdt[7];

/* Configure one flat 4 GiB segment with the supplied access permissions. */
static void set_entry(unsigned int i, uint8_t access, uint8_t flags)
{
	kernel_gdt[i].limit_low = 0xffff;
	kernel_gdt[i].base_low = 0;
	kernel_gdt[i].base_middle = 0;
	kernel_gdt[i].access = access;
	kernel_gdt[i].granularity = (uint8_t)(0xc0 | flags);
	kernel_gdt[i].base_high = 0;
}

void gdt_init(void)
{
	struct gdt_pointer pointer;
	kernel_gdt[0] = (struct gdt_entry){0};
	set_entry(1, 0x9a, 0x0f); /* ring 0 executable code */
	set_entry(2, 0x92, 0x0f); /* ring 0 data */
	set_entry(3, 0x92, 0x0f); /* ring 0 stack */
	set_entry(4, 0xfa, 0x0f); /* ring 3 executable code */
	set_entry(5, 0xf2, 0x0f); /* ring 3 data */
	set_entry(6, 0xf2, 0x0f); /* ring 3 stack */
	pointer.limit = (uint16_t)(sizeof(kernel_gdt) - 1);
	pointer.base = (uint32_t)kernel_gdt;
	/* Load the new table, reload CS with a far jump, then load the kernel
	 * data and stack selectors into the segment registers. */
	__asm__ volatile("lgdt (%0)\n\t"
		"ljmp $0x08, $1f\n"
		"1:\n\t"
		"mov $0x10, %%ax\n\t"
		"mov %%ax, %%ds\n\t"
		"mov %%ax, %%es\n\t"
		"mov %%ax, %%fs\n\t"
		"mov %%ax, %%gs\n\t"
		"mov $0x18, %%ax\n\t"
		"mov %%ax, %%ss\n"
		: : "r"(&pointer) : "eax", "memory");
}

uint32_t gdt_address(void) { return (uint32_t)kernel_gdt; }
uint32_t gdt_size(void) { return (uint32_t)sizeof(kernel_gdt); }
