#include "keyboard.h"

#define KEYBOARD_DATA_PORT	 0x60
#define KEYBOARD_STATUS_PORT 0x64

// Read a byte from an x86 I/O port
static inline uint8_t	inb(uint16_t port) {
	uint8_t ret;
	__asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
	return ret;
}

// Translation table for Scan Code Set 1 (Index = Scancode)
static const char	scancode_ascii_map[] = {
	0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
	'\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
	0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',
	'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',	0, '*', 0, ' '
};

// Poll port 0x64 bit 0 until key data is ready, then read port 0x60
uint8_t	keyboard_read_scancode(void) {
	while (!(inb(KEYBOARD_STATUS_PORT) & 1)) {
		// CPU polling loop: wait until output buffer has data
	}
	return inb(KEYBOARD_DATA_PORT);
}

/* Translate US set-1 make codes, tracking each Shift key independently. */
char keyboard_getc(void)
{
	static unsigned int shifts;
	static const char plain[] = "1234567890-=[];'\x60\\,./";
	static const char shifted[] = "!@#$%^&*()_+{}:\"~|<>?";

	for (;;) {
		uint8_t code = keyboard_read_scancode();
		if (code == 0xe0 || code == 0xe1) {
			/* Extended keys and Pause do not belong to the base map. */
			unsigned int remaining = code == 0xe0 ? 1 : 5;
			while (remaining--) keyboard_read_scancode();
			continue;
		}
		uint8_t key = code & 0x7f;
		if (key == 0x2a || key == 0x36) {
			unsigned int bit = key == 0x2a ? 1u : 2u;
			if (code & 0x80) shifts &= ~bit;
			else shifts |= bit;
			continue;
		}
		if (code >= sizeof(scancode_ascii_map)) continue;
		char c = scancode_ascii_map[code];
		if (!c) continue;
		if (shifts) {
			if (c >= 'a' && c <= 'z') return c - 'a' + 'A';
			for (unsigned int i = 0; plain[i]; ++i)
				if (c == plain[i]) return shifted[i];
		}
		return c;
	}
}
