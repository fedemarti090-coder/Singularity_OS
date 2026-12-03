CXX = g++
AS  = nasm
LD  = ld

CXXFLAGS = -m32 -ffreestanding -fno-threadsafe-statics -O2 -Wall -Wextra -fno-exceptions -fno-rtti -std=c++20
ASFLAGS  = -f elf32
LDFLAGS  = -m elf_i386 -T linker.ld -nostdlib

QEMU = "/mnt/c/Program Files/qemu/qemu-system-x86_64.exe"

build/boot.o: boot.asm
	mkdir -p build
	$(AS) $(ASFLAGS) boot.asm -o $@

build/kernel.o: kernel.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) -c kernel.cpp -o $@

build/kernel.bin: build/boot.o build/kernel.o linker.ld
	$(LD) $(LDFLAGS) build/boot.o build/kernel.o -o $@

build/os.iso: build/kernel.bin
	mkdir -p build/isodir/boot/grub
	cp build/kernel.bin build/isodir/boot/kernel.bin
	printf 'set timeout=0\nset default=0\nmenuentry "V2" {\n\tmultiboot /boot/kernel.bin\n\tboot\n}\n' > build/isodir/boot/grub/grub.cfg
	grub-mkrescue -o $@ build/isodir

run: build/os.iso
	mkdir -p /mnt/c/temp
	cp build/os.iso /mnt/c/temp/v2.iso
	$(QEMU) -cdrom C:/temp/v2.iso -serial stdio

clean:
	rm -rf build /mnt/c/temp/v2.iso