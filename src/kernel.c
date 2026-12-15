#include "vga.h"
#include "libk.h"
#include "keyboard.h"
#include "gdt.h"

extern uint8_t stack_bottom[];
extern uint8_t stack_top[];

/* Read a byte from an x86 I/O port. */
static inline uint8_t inb(uint16_t port)
{
	uint8_t value;
	__asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
	return value;
}

/* Write a byte to an x86 I/O port. */
static inline void outb(uint16_t port, uint8_t value)
{
	__asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

/* Request poweroff on the default QEMU PC, then halt if still running. */
static void stop_cpu(void)
{
	kprintf("System halted. You can close the virtual machine.\n");
	__asm__ volatile("cli");
	__asm__ volatile("outw %0, %1" : : "a"((uint16_t)0x2000), "d"((uint16_t)0x604));
	for (;;) __asm__ volatile("hlt");
}

/* Ask the keyboard controller to pulse the CPU reset line. */
static void reboot(void)
{
	/* If the controller is absent or busy, reset via a triple fault. */
	struct {
		uint16_t limit;
		uint32_t base;
	} __attribute__((packed)) empty_idt = {0, 0};

	__asm__ volatile("cli");
	for (unsigned int poll = 0; poll < 65536; ++poll) {
		if (!(inb(0x64) & 2)) {
			outb(0x64, 0xfe);
			break;
		}
	}
	/* With no valid IDT entries, even the double fault cannot be handled. */
	__asm__ volatile("lidt %0\n\tud2" : : "m"(empty_idt) : "memory");
	__builtin_unreachable();
}

/* Print the active kernel stack from ESP towards the stack's upper bound.
 * Limit the output to 16 words so it remains readable on the VGA console. */
static void print_stack(void)
{
	uint32_t *sp;
	__asm__ volatile("mov %%esp, %0" : "=r"(sp));
	kprintf("Kernel stack: %p .. %p (ESP=%p)\n",
		stack_bottom, stack_top, sp);
	for (uint32_t *p = sp; p < (uint32_t *)stack_top && p < sp + 16; ++p)
		kprintf("  %p: 0x%x\n", p, *p);
}

/* Show the commands supported by the debugging shell. */
static void help(void)
{
	kprintf("Commands: help, clear, stack, gdt, echo <text>, halt, reboot\n");
}

/* Split the command name from its optional argument and dispatch it. */
static void run_command(char *line)
{
	char *arg = line;
	while (*arg && *arg != ' ') ++arg;
	if (*arg) *arg++ = '\0';
	while (*arg == ' ') ++arg;
	if (strcmp(line, "help") == 0) help();
	else if (strcmp(line, "clear") == 0) vga_clear();
	else if (strcmp(line, "stack") == 0) print_stack();
	else if (strcmp(line, "gdt") == 0)
		kprintf("GDT loaded at %p, %u bytes (required address 0x800)\n",
			(uint32_t *)gdt_address(), gdt_size());
	else if (strcmp(line, "echo") == 0) kprintf("%s\n", arg);
	else if (strcmp(line, "halt") == 0) stop_cpu();
	else if (strcmp(line, "reboot") == 0) reboot();
	else if (*line) kprintf("Unknown command: %s (try help)\n", line);
}

void kernel_main(void)
{
	char line[128];
	size_t length = 0;

	vga_init();
	/* Install our GDT before entering the kernel command loop. */
	gdt_init();
	kprintf("KFS-2: GDT & Stack\nGDT: %p, %u bytes\n",
		(uint32_t *)gdt_address(), gdt_size());
	kprintf("Type help for commands.\n> ");
	for (;;) {
		char c = keyboard_getc();
		/* Execute a completed line, or edit the current command buffer. */
		if (c == '\r' || c == '\n') {
			vga_putchar('\n');
			line[length] = '\0';
			run_command(line);
			length = 0;
			kprintf("> ");
		} else if (c == '\b') {
			if (length) { --length; vga_putchar('\b'); }
		} else if (c >= 32 && c <= 126 && length < sizeof(line) - 1) {
			line[length++] = c;
			vga_putchar(c);
		}
	}
}
