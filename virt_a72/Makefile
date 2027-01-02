CC = aarch64-elf-gcc
CFLAGS = -mcpu=cortex-a72 -ffreestanding -mgeneral-regs-only
mstrict-align \
		-std=gnu11 -02 -g -Wall -Wextra
OBJS = boot.o kernel.o
QEMU = qemu-system-aarch64 -M virt -cpu cortex-a72 -m 128M -nographic

myos.elf: $(OBJS) linker.ld
	$(CC) -T linker.ld -nostdlib -o $@ $(OBJS) -lgcc

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.S
	$(CC) $(CFLAGS) -c $< -o $@

run: myos.elf
	$(QEMU) -kernel myos.elf

debug: myos.elf
	$(QEMU) -kernel myos.elf -s -S

clean:
	rm -f *.o myos.elf

.PHONY: run debug clean