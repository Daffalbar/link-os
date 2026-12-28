
CXX = g++
ASM = nasm

BUILD_DIR = build
ISO_DIR = $(BUILD_DIR)/iso
KERNEL = $(BUILD_DIR)/link-os.elf
ISO = $(BUILD_DIR)/link-os.iso

LIMINE_DIR = tools/limine

CXXFLAGS = \
    -std=c++20 \
    -O2 \
    -Wall \
    -Wextra \
    -ffreestanding \
    -fno-builtin \
    -fno-exceptions \
    -fno-rtti \
    -fno-stack-protector \
    -fno-pic \
    -fno-pie \
    -m64 \
    -mno-red-zone \
    -mcmodel=kernel \
    -mno-mmx \
    -mno-sse \
    -mno-sse2 \
    -mno-80387 \
    -Iinclude

ASMFLAGS = -f elf64

LDFLAGS = \
    -nostdlib \
    -static \
    -no-pie \
    -Wl,-T,boot/linker.ld \
    -Wl,-z,max-page-size=0x1000

.PHONY: all clean iso run

all: iso

SOURCES := $(shell find kernel -name '*.cpp')
ASM_SOURCES := $(shell find kernel -name '*.asm')

OBJECTS := $(SOURCES:%.cpp=$(BUILD_DIR)/%.o)
ASM_OBJECTS := $(patsubst %.asm,$(BUILD_DIR)/%_asm.o,$(ASM_SOURCES))

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

<<<<<<< HEAD
$(BUILD_DIR)/%_asm.o: %.asm
	@mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@

$(KERNEL): $(OBJECTS) $(ASM_OBJECTS) boot/linker.ld
	$(CXX) $(LDFLAGS) $(OBJECTS) $(ASM_OBJECTS) -o $@
=======
ASM_OBJ := build/kernel/process/switch.o

$(ASM_OBJ): kernel/process/switch.asm
	@mkdir -p $(dir $@)
	nasm -f elf64 $< -o $@

$(KERNEL): $(OBJECTS) $(ASM_OBJ) boot/linker.ld
	$(CXX) $(LDFLAGS) $(OBJECTS) $(ASM_OBJ) -o $@
>>>>>>> b814f52d914e2cc986330b386a1a81d31fe8b6c9

-include $(OBJECTS:.o=.d)

iso: $(KERNEL)
	mkdir -p $(ISO_DIR)/boot
$(BUILD_DIR)/%_asm.o: %.asm
	@mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@

$(KERNEL): $(OBJECTS) $(ASM_OBJECTS) boot/linker.ld
	$(CXX) $(LDFLAGS) $(OBJECTS) $(ASM_OBJECTS) -o $@	mkdir -p $(ISO_DIR)/EFI/BOOT

	cp $(KERNEL) $(ISO_DIR)/boot/link-os.elf
	cp boot/limine.conf $(ISO_DIR)/limine.conf

	cp $(LIMINE_DIR)/limine-bios.sys $(ISO_DIR)/boot/
	cp $(LIMINE_DIR)/limine-bios-cd.bin $(ISO_DIR)/boot/
	cp $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_DIR)/boot/
	cp $(LIMINE_DIR)/BOOTX64.EFI $(ISO_DIR)/EFI/BOOT/

	xorriso -as mkisofs \
		-R -r -J \
		-hfsplus -apm-block-size 2048 \
		-b boot/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		--efi-boot boot/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		$(ISO_DIR) -o $(ISO)

	./$(LIMINE_DIR)/limine bios-install $(ISO)

run: iso
	qemu-system-x86_64 -M pc -m 512M -cdrom $(ISO) -boot d

clean:
	rm -rf $(BUILD_DIR)
