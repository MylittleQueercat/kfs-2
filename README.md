# KFS-2 · GDT & Stack

You spawn in 32-bit protected mode with a VGA text screen and a blinking cursor. The main quest is to build a Global Descriptor Table (GDT) at physical address `0x800`, load it, and peek at the kernel stack.

## Boot the kernel

The bootable image is in the repo. Fire it up with QEMU.

```sh
qemu-system-i386 -cdrom kfs2.iso
```

To build from source, install GNU Make, GCC with 32-bit x86 support, NASM, GNU ld, and QEMU. Run `make run` from the repo root to compile and boot the kernel directly. To rebuild the ISO, run `make iso`. The Makefile uses a local GRUB rescue tool with i386-pc modules and xorriso, or falls back to Podman.

## First run

Type `gdt`. You should see `0x800` and `56 bytes`. Slot zero is empty. The kernel and user each get a code segment, a data segment, and a stack segment. Seven slots, eight bytes each.

Now type `stack`. Start at ESP and read down the screen. Each row shows a memory address on the left and the 32-bit word stored there on the right. You get up to 16 rows per dump.

| Command | What it does |
| --- | --- |
| `help` | List the available commands. |
| `gdt` | Show the GDT address and size. |
| `stack` | Dump the current kernel stack. |
| `echo GG` | The kernel says GG back. |
| `clear` | Clear the screen. |
| `reboot` | Boot again. One more run. |
| `halt` | Power off the default QEMU machine. |

## Source tour

Follow the [boot entry](boot/boot.asm) into the kernel. The [GDT setup](src/gdt.c) builds the descriptors and loads GDTR. The [debug shell](src/kernel.c) handles commands and prints the stack. For the full assignment, see the [KFS-2 subject](kfs-2.pdf).
