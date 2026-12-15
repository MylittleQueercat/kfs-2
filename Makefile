NAME		= kernel.bin
ISO			= kfs2.iso
GRUB_RESCUE := $(shell command -v grub2-mkrescue || command -v grub-mkrescue)
GRUB_FLAGS = --fonts= --themes= --locales= --install-modules="biosdisk iso9660 normal multiboot"

CC			= gcc
ASM			= nasm
LD			= ld

CFLAGS		= -m32 -march=i386 -ffreestanding -fno-pie -Wall -Wextra -Werror -Iinclude \
				-fno-builtin -fno-exceptions -fno-stack-protector -nostdlib -nodefaultlibs
ASMFLAGS	= -f elf32
LDFLAGS 	= -m elf_i386 -T linker.ld

SRC_ASM		= boot/boot.asm
SRC_C		= src/kernel.c \
				src/vga.c \
				src/string.c \
				src/printf.c \
				src/keyboard.c

SRC_C		+= src/gdt.c
OBJ			= $(SRC_ASM:.asm=.o) $(SRC_C:.c=.o)

all: $(NAME)

$(NAME): $(OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $(NAME) $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

%.o: %.asm
	$(ASM) $(ASMFLAGS) -o $@ $<

iso: $(NAME)
	mkdir -p isodir/boot/grub
	cp $(NAME) isodir/boot/$(NAME)
	printf 'set timeout=0\nset default=0\nmenuentry "KFS-2" {\n\tmultiboot /boot/$(NAME)\n}\n' \
		> isodir/boot/grub/grub.cfg
ifneq ($(GRUB_RESCUE),)
	$(GRUB_RESCUE) $(GRUB_FLAGS) -d /usr/lib/grub/i386-pc -o $(ISO) isodir
else
	podman run --rm \
		-v $(PWD)/isodir:/isodir:ro \
		-v $(PWD):/output \
		docker.io/library/debian:bookworm-slim \
		bash -c "apt-get update && apt-get install -y grub-pc-bin xorriso 2>/dev/null | tail -3 && \
				grub-mkrescue $(GRUB_FLAGS) -d /usr/lib/grub/i386-pc -o /output/$(ISO) /isodir"
endif
	@echo "Size of ISO: "
	@ls -lh $(ISO)

run: $(NAME)
	qemu-system-i386 -kernel $(NAME)

run-iso: iso
	qemu-system-i386 -cdrom $(ISO)

clean:
	rm -f $(OBJ) $(SRC_C:.c=.d)

fclean: clean
	rm -f $(NAME) $(ISO)
	rm -rf isodir

re: fclean all

-include $(SRC_C:.c=.d)

.PHONY: all clean fclean re run run-iso iso
