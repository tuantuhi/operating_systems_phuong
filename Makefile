# =======================
# Toolchain
# =======================
AS = nasm
CC = gcc
LD = ld

# =======================
# Directories / Target
# =======================
SRCDIR   := src
BOOTDIR  := boot
INCDIR   := include
BUILDDIR := build
TARGET   := $(BUILDDIR)/myos.bin

# =======================
# Flags
# =======================
CFLAGS  := -m32 -ffreestanding -Wall -Wextra -fno-stack-protector -fno-pic \
           -nostdlib -nostartfiles -nodefaultlibs -I$(INCDIR)
ASFLAGS := -f elf32
LDFLAGS := -m elf_i386 -T linker.ld

# =======================
# Objects
# =======================
C_OBJS := \
	$(BUILDDIR)/kernel.o \
	$(BUILDDIR)/drivers/keyboard.o \
	$(BUILDDIR)/gdt/gdt.o \
	$(BUILDDIR)/gdt/tss.o \
	$(BUILDDIR)/idt/idt.o \
	$(BUILDDIR)/idt/interrupts.o \
	$(BUILDDIR)/idt/pic.o \
	$(BUILDDIR)/idt/ports.o \
	$(BUILDDIR)/idt/timer.o \
	$(BUILDDIR)/lib/std.o \
	$(BUILDDIR)/lib/string.o \
	$(BUILDDIR)/memory/frame.o \
	$(BUILDDIR)/memory/kheap.o \
	$(BUILDDIR)/memory/paging.o \
	$(BUILDDIR)/process/preemptive.o \
	$(BUILDDIR)/process/process.o \
	$(BUILDDIR)/process/usermode.o

ASM_OBJS := \
	$(BUILDDIR)/boot.o \
	$(BUILDDIR)/interrupt_stubs.o \
	$(BUILDDIR)/gdt/tss_flush.o \
	$(BUILDDIR)/memory/paging_asm.o \
	$(BUILDDIR)/process/usermode_asm.o

OBJS := $(ASM_OBJS) $(C_OBJS)

# =======================
# QEMU (WSL-safe)
# =======================
QEMU := qemu-system-i386

ifeq ($(LOG),1)
QEMU_LOG := -d guest_errors,int,cpu_reset -D qemu.log
else
QEMU_LOG :=
endif

# Tối giản để né WSLg/GTK/iothread: không net, không audio, chạy TCG
QEMUFLAGS := -machine pc \
             -accel tcg \
             -smp 1 -m 512M \
             -no-reboot -no-shutdown \
             -net none \
             $(QEMU_LOG)

# =======================
# Rules
# =======================
.PHONY: all clean run run_serial run_curses run_curses_old

all: $(TARGET)

$(TARGET): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

# Compile kernel.c (root) -> build/kernel.o
$(BUILDDIR)/kernel.o: kernel.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile src/*.c -> build/*.o
$(BUILDDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Assemble boot code
$(BUILDDIR)/boot.o: $(BOOTDIR)/boot.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILDDIR)/interrupt_stubs.o: $(BOOTDIR)/interrupt_stubs.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

# Assemble other .s under src/
$(BUILDDIR)/gdt/tss_flush.o: $(SRCDIR)/gdt/tss_flush.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILDDIR)/memory/paging_asm.o: $(SRCDIR)/memory/paging.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILDDIR)/process/usermode_asm.o: $(SRCDIR)/process/usermode.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

# =======================
# Run targets
# =======================
run: all
	$(QEMU) $(QEMUFLAGS) \
		-kernel $(TARGET)

# Chạy chắc chắn thấy log (khuyến nghị)
run_serial: all
	$(QEMU) $(QEMUFLAGS) \
		-nographic \
		-serial mon:stdio \
		-kernel $(TARGET)

# VGA text-mode trong terminal (có thể blank nếu guest không ở text mode)
run_curses: all
	$(QEMU) $(QEMUFLAGS) \
		-display curses \
		-serial mon:stdio \
		-kernel $(TARGET)

run: all
	$(QEMU) $(QEMUFLAGS) \
		-serial stdio \
		-kernel $(TARGET)

clean:
	rm -rf $(BUILDDIR)/*
