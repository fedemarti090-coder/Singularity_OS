CXX = g++
AS = nasm
LD = ld

CXXFLAGS = -m32 -ffreestanding -fno-threadsafe-statics -O2 -Wall -Wextra -fno-exceptions -fno-rtti -std=c++20 -Iinclude -Iinclude/core -Iinclude/gfx
ASFLAGS = -f elf32
LDFLAGS = -m elf_i386 -T linker.ld -nostdlib

QEMU = "/mnt/c/Program Files/qemu/qemu-system-x86_64.exe"
BUILD_DIR = build
SRC_CORE = src/core
SRC_GFX = src/gfx
INC_CORE = include/core
INC_GFX = include/gfx
INITRD_DIR = initrd
INITRD_TAR = $(BUILD_DIR)/initrd.tar
ISO_PATH = $(BUILD_DIR)/os.iso
WIN_ISO_PATH = C:/temp/v2.iso

OBJS = \
	$(BUILD_DIR)/boot.o \
	$(BUILD_DIR)/gdt_flush.o \
	$(BUILD_DIR)/idt_load.o \
	$(BUILD_DIR)/serial.o \
	$(BUILD_DIR)/memory.o \
	$(BUILD_DIR)/gdt.o \
	$(BUILD_DIR)/idt.o \
	$(BUILD_DIR)/pic.o \
	$(BUILD_DIR)/timer.o \
	$(BUILD_DIR)/pmm.o \
	$(BUILD_DIR)/paging.o \
	$(BUILD_DIR)/heap.o \
	$(BUILD_DIR)/initrd.o \
	$(BUILD_DIR)/framebuffer.o \
	$(BUILD_DIR)/primitives.o \
	$(BUILD_DIR)/backbuffer.o \
	$(BUILD_DIR)/background.o \
	$(BUILD_DIR)/dirty_rect.o \
	$(BUILD_DIR)/kernel.o

all: $(ISO_PATH)

$(BUILD_DIR)/boot.o: boot.asm
	mkdir -p $(BUILD_DIR)
	$(AS) $(ASFLAGS) boot.asm -o $@

$(BUILD_DIR)/gdt_flush.o: $(SRC_CORE)/gdt_flush.asm
	mkdir -p $(BUILD_DIR)
	$(AS) $(ASFLAGS) $(SRC_CORE)/gdt_flush.asm -o $@

$(BUILD_DIR)/idt_load.o: $(SRC_CORE)/idt_load.asm
	mkdir -p $(BUILD_DIR)
	$(AS) $(ASFLAGS) $(SRC_CORE)/idt_load.asm -o $@

$(BUILD_DIR)/serial.o: $(SRC_CORE)/serial.cpp $(INC_CORE)/serial.hpp $(INC_CORE)/io.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/serial.cpp -o $@

$(BUILD_DIR)/memory.o: $(SRC_CORE)/memory.cpp $(INC_CORE)/memory.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/memory.cpp -o $@

$(BUILD_DIR)/gdt.o: $(SRC_CORE)/gdt.cpp $(INC_CORE)/gdt.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/gdt.cpp -o $@

$(BUILD_DIR)/idt.o: $(SRC_CORE)/idt.cpp $(INC_CORE)/idt.hpp $(INC_CORE)/pic.hpp $(INC_CORE)/serial.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/idt.cpp -o $@

$(BUILD_DIR)/pic.o: $(SRC_CORE)/pic.cpp $(INC_CORE)/pic.hpp $(INC_CORE)/io.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/pic.cpp -o $@

$(BUILD_DIR)/timer.o: $(SRC_CORE)/timer.cpp $(INC_CORE)/timer.hpp $(INC_CORE)/pic.hpp $(INC_CORE)/io.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/timer.cpp -o $@

$(BUILD_DIR)/pmm.o: $(SRC_CORE)/pmm.cpp $(INC_CORE)/pmm.hpp $(INC_CORE)/multiboot.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/pmm.cpp -o $@

$(BUILD_DIR)/paging.o: $(SRC_CORE)/paging.cpp $(INC_CORE)/paging.hpp $(INC_CORE)/pmm.hpp $(INC_CORE)/memory.hpp $(INC_CORE)/serial.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/paging.cpp -o $@

$(BUILD_DIR)/heap.o: $(SRC_CORE)/heap.cpp $(INC_CORE)/heap.hpp $(INC_CORE)/pmm.hpp $(INC_CORE)/memory.hpp $(INC_CORE)/paging.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/heap.cpp -o $@

$(BUILD_DIR)/initrd.o: $(SRC_CORE)/initrd.cpp $(INC_CORE)/initrd.hpp $(INC_CORE)/multiboot.hpp $(INC_CORE)/memory.hpp $(INC_CORE)/serial.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_CORE)/initrd.cpp -o $@

$(BUILD_DIR)/framebuffer.o: $(SRC_GFX)/framebuffer.cpp $(INC_GFX)/framebuffer.hpp $(INC_CORE)/multiboot.hpp $(INC_CORE)/paging.hpp $(INC_CORE)/pmm.hpp $(INC_CORE)/memory.hpp $(INC_CORE)/serial.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_GFX)/framebuffer.cpp -o $@

$(BUILD_DIR)/primitives.o: $(SRC_GFX)/primitives.cpp $(INC_GFX)/primitives.hpp $(INC_GFX)/types.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_GFX)/primitives.cpp -o $@

$(BUILD_DIR)/backbuffer.o: $(SRC_GFX)/backbuffer.cpp $(INC_GFX)/backbuffer.hpp $(INC_GFX)/primitives.hpp $(INC_GFX)/types.hpp $(INC_CORE)/heap.hpp $(INC_CORE)/memory.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_GFX)/backbuffer.cpp -o $@

$(BUILD_DIR)/background.o: $(SRC_GFX)/background.cpp $(INC_GFX)/background.hpp $(INC_GFX)/primitives.hpp $(INC_GFX)/types.hpp $(INC_CORE)/initrd.hpp $(INC_CORE)/heap.hpp $(INC_CORE)/memory.hpp $(INC_CORE)/serial.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_GFX)/background.cpp -o $@

$(BUILD_DIR)/dirty_rect.o: $(SRC_GFX)/dirty_rect.cpp $(INC_GFX)/dirty_rect.hpp $(INC_GFX)/backbuffer.hpp $(INC_GFX)/primitives.hpp $(INC_GFX)/types.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(SRC_GFX)/dirty_rect.cpp -o $@

$(BUILD_DIR)/kernel.o: kernel.cpp $(INC_CORE)/serial.hpp $(INC_CORE)/memory.hpp $(INC_CORE)/gdt.hpp $(INC_CORE)/idt.hpp $(INC_CORE)/pic.hpp $(INC_CORE)/timer.hpp $(INC_CORE)/pmm.hpp $(INC_CORE)/paging.hpp $(INC_CORE)/heap.hpp $(INC_CORE)/multiboot.hpp $(INC_CORE)/initrd.hpp $(INC_GFX)/framebuffer.hpp $(INC_GFX)/types.hpp $(INC_GFX)/primitives.hpp $(INC_GFX)/backbuffer.hpp $(INC_GFX)/background.hpp $(INC_GFX)/dirty_rect.hpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c kernel.cpp -o $@

$(INITRD_TAR): $(wildcard $(INITRD_DIR)/*)
	mkdir -p $(BUILD_DIR) $(INITRD_DIR)
	tar --format=ustar -cf $@ -C $(INITRD_DIR) .

$(BUILD_DIR)/kernel.bin: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) $(OBJS) -o $@

$(ISO_PATH): $(BUILD_DIR)/kernel.bin $(INITRD_TAR)
	mkdir -p $(BUILD_DIR)/isodir/boot/grub
	cp $(BUILD_DIR)/kernel.bin $(BUILD_DIR)/isodir/boot/kernel.bin
	cp $(INITRD_TAR) $(BUILD_DIR)/isodir/boot/initrd.tar
	printf 'set timeout=0\nset default=0\nmenuentry "Singularity" {\n\tmultiboot /boot/kernel.bin\n\tmodule /boot/initrd.tar\n\tboot\n}\n' > $(BUILD_DIR)/isodir/boot/grub/grub.cfg
	grub-mkrescue -o $@ $(BUILD_DIR)/isodir

run: $(ISO_PATH)
	mkdir -p /mnt/c/temp
	cp $(ISO_PATH) /mnt/c/temp/v2.iso
	$(QEMU) -cdrom $(WIN_ISO_PATH) -serial stdio

clean:
	rm -rf $(BUILD_DIR) /mnt/c/temp/v2.iso