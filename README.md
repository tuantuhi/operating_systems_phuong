# operating_systems
Repository for operating systems

## Required tools
You'll need a cross-compiler toolchain to build code for your target machine (i386) from your host machine (likely x86_64).

```bash
sudo apt-get update
sudo apt install build-essential nasm qemu-system-x86
```

- build-essential: Includes the GCC compiler, make, and other essential utilities.
- nasm: A popular assembler for x86.
- genisoimage: We'll use this to create a bootable ISO file.
- qemu-system-x86: A fantastic emulator to test your OS without needing a physical machine.

## Prepare codeset
You can skip this section if you just want to run my code under [Run your OS](#run-your-os).

### 1. Assembly code
This file include 2 parts:
- `Indentify the kernel`: The first part, the `Multiboot header`, acts like an ID card. It contains a special "magic number" (`0x1BADB002`) that the bootloader (GRUB) looks for to confirm that your file is a valid, bootable kernel. Dont ask me more, just content from gemini and i know that it should be that address and cannot be other address
- Start the kernel: The second part is the entry point (`_start`). After `GRUB` loads your kernel into memory, it jumps to this code. This code does two simple but critical things: Disable interupt (`cli`) and call main function (`call main`)

In short, `boot.s` is the essential bridge that allows the GRUB bootloader to find, verify, and start your C-based kernel code.

### 2. Linker
During the linking stage, the linker will resolve this by finding the `kmain` function in your compiled C object files and connecting the call `kmain` instruction in your assembly to the actual C code.

<img src="imgs/memory_layout.png" width="500">

### 3. Programmable Interval Timer (PIT)
3.1. How PIT works

The PIT is a simple hardware chip that can be programmed to fire an interrupt at a set frequency. It's connected to `IRQ0` (Interrupt Request 0) on the `Programmable Interrupt Controller` (PIC). By default, `IRQ0` is mapped to `interrupt vector 32`.

So, the process will be:
- Set up an interrupt handler for interrupt #32.
- Program the PIT with your desired frequency.
- Re-enable interrupts and let it run.

## Run your OS

```bash
# Compile your code
make

# Run you OS
make run

# Clean all
make clean
```

# Tiny x86 OS learning project

This repository contains a minimal educational operating system for x86 protected mode written in C and a little assembly. It boots with GRUB, sets up GDT and IDT, remaps the PIC, programs the PIT timer, and prints to screen using a tiny standard library.

## What is new in this version

A simple preemptive round robin scheduler has been added. The timer interrupt from the PIT increments a global tick counter and when the configured time slice expires the kernel saves the context of the current process and switches to the next ready process in the circular queue. The design keeps your existing code intact and only plugs in small integration points.

* New headers and sources
  * include/process/preemptive.h
  * src/process/preemptive.c

* Small and safe edits
  * src/idt/timer.c now calls preemptive_on_tick inside the timer handler
  * kernel.c calls preemptive_init after init_timer
  * src/process/process.c exposes two tiny accessors for the ready queue
  * Makefile includes src/process/preemptive.c

## Directory layout

* include
  * idt
    * idt.h and interrupts.h and timer.h
  * process
    * process.h and preemptive.h
  * lib
    * std.h and define.h
* src
  * idt
    * idt.c and interrupts.c and pic.c and ports.c and timer.c
  * process
    * process.c and preemptive.c
  * lib
    * std.c
* kernel.c
* linker.ld
* Makefile
* README.md

## Build and run

Requirements

* nasm if your boot path uses assembly stubs
* qemu or bochs for running the image
* make

Typical steps
* make
* run the produced image with qemu
* confirm that the timer ticks and that context switches happen when more than one process exists

## Processes and PCB

The project defines a Process Control Block type named pcb_t. Each pcb contains the saved cpu state and a next pointer. All runnable processes are kept in a circular queue called ready_queue which lives in src process process.c

Creating a process
* call create_process with a function pointer to your entry routine
* the function will allocate a stack from the internal array and build an initial cpu state so that the process starts at your entry routine when scheduled for the first time

## Preemptive scheduling model

Policy
* round robin among READY processes in the circular queue

Time slice configuration
* the PIT is initialized in hertz with init_timer
* preemptive_init sets the number of ticks per time slice
* example in kernel.c uses init_timer one hundred and preemptive_init ten which means one switch every ten timer ticks

Where context is saved and restored
* timer.c calls preemptive_on_tick with a pointer to the registers structure built by the ISR stub
* preemptive.c copies general purpose registers and esp and eip and eflags from the interrupt frame into the current pcb cpu state then loads the next pcb cpu state back into the interrupt frame
* after the C handler returns the assembly stub finishes and iret jumps into the next process

Integration helpers

Two tiny accessors are provided in src process process.c so that the scheduler does not need to see internal globals directly
* pcb_t* process_get_ready_queue void
* void process_set_ready_queue pcb_t* head

## API quick reference

Initialization
* void preemptive_init uint32_t slice_ticks

Timer hook
* void preemptive_on_tick registers_t* regs

Process creation
* void create_process void entry_point

## How to add demo tasks

* write two simple functions taskA and taskB with infinite loops that print different characters or messages and call std_print periodically
* call create_process taskA and create_process taskB during kernel start after process_init
* build and run and observe alternating output when the time slice expires

## Troubleshooting

No context switch happens
* ensure that preemptive_on_tick is actually called inside timer_handler in src idt timer.c
* ensure that more than one process is in the READY state
* ensure that preemptive_init was called and that slice_ticks is greater than zero

Build error mentioning unknown fields in cpu_state_t
* align the field names used in preemptive.c with your cpu_state_t definition in include process process.h
* the code assumes the presence of general purpose registers and esp and eip and eflags

Triple fault or reboot on switch
* check that stacks are correctly aligned and that the initial pcb cpu state has a valid eip and esp
* confirm that interrupts are enabled with sti only after IDT and PIC and PIT are initialized

## Future extensions

Ideas can add next
* process states BLOCKED and SLEEPING with a wait queue
* priorities and a multi level feedback queue
* voluntary yield that calls the same context save and next select path

## Credits

Based on the original code in this repository created for educational purposes. Preemptive scheduling layer authored by adding the smallest possible changes so that readers can study the core OS pieces independently.
# my_os
# my_os
# my_os
# operating-system
