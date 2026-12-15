#ifndef GDT_H
#define GDT_H

#include "libk.h"

#define GDT_KERNEL_CODE 0x08
#define GDT_KERNEL_DATA 0x10
#define GDT_KERNEL_STACK 0x18
#define GDT_USER_CODE 0x20
#define GDT_USER_DATA 0x28
#define GDT_USER_STACK 0x30

void gdt_init(void);
uint32_t gdt_address(void);
uint32_t gdt_size(void);

#endif
