/*
   This linker script is the structural backbone of this isolated subsystem.
   It takes a chaotic collection of object files (.o) and organizes them into a pristine,
   contiguous, position-independent machine image (phymod.bin).

   Because we are building a raw firmware payload rather than a standard hosted Linux application,
   this script forces a highly customized layout that allows the binary to be injected anywhere in RAM and execute flawlessly.

   Here is the extensive architectural explanation of how this script constructs the firmware island, followed by the cleaned-up file.

   Architectural Breakdown

   1. The Virtual Origin (. = 0x0;)
   In a standard application, the linker assigns absolute hardware memory destinations (e.g., 0x80000000).
   In this script, the location counter (.) is set to 0x0.

   Because the codebase is compiled with position-independent flags (-fPIC),
   the compiler calculates all jumps and variable lookups as relative displacements from this base point.
   Setting the origin to 0x0 means that the resulting binary's internal addresses match their exact byte offsets from the beginning of the file.

   2. The Absolute Entry Constraint (*(.text.first))
   A raw binary payload has no ELF header to designate an entry point address.
   When U-Boot jumps to the heap memory address where we copied the payload, it starts executing blindly at Offset Byte 0.

   Byte 0x0                     GOTBEGIN                   GOT_END_
   ┌───────────────────────────┬───────────┬──────────────┬─────────┬───────────┐
   │ .text.first               │ .text     │ GOTBEGIN     │ .got    │ GOT_END_  │
   │ (phymod_isolated_lib_init)│ (SDK Ops) │ (0x474F...N) │ Entries │ (0x47..._)│
   └───────────────────────────┴───────────┴──────────────┴─────────┴───────────┘
   To ensure the initialization code runs first, the script forces the section .text.first to the absolute top of the memory map.
   Because we tagged phymod_isolated_lib_init with __attribute__((section(".text.first"))) in the C code, the linker places that exact function at byte 0x0.

   3. The Fortified GOT Cookie Strategy
   When compiling position-independent code, the compiler routes all global variable references through a pointer table called the Global Offset Table (GOT).
   In a hosted OS environment, the program loader automatically patches this table at runtime. On bare metal, we must patch it ourrselves.

   To achieve this without compiling a heavy ELF parsing engine inside the bootloader, this script uses a technique called Cookie Fortification:

   - It forces 8-byte alignment (. = ALIGN(8);).
   - It inserts a literal 64-bit hex cookie 0x474F54424547494E ("GOTBEGIN") directly into the binary layout right before the GOT table starts.
   - It places all compiler-generated .got, .got.net, and .got.plt entries.
   - It drops a closing 64-bit hex cookie 0x474F545F454E445F ("GOT_END_") right after the table ends.

   This allows our runtime routine to scan through memory using raw register reads, detect these unique signatures,
   map out the precise table boundaries, and apply the relocation base offset cleanly.

   Both cookie values are defined once in phymod_got_cookie.h and shared with phymod_interface_export.c
   via the C preprocessor, so this script and the runtime scanner can never drift out of sync.

   4. BSS Structural Isolation
   The .bss section holds all global and static variables that default to a value of zero (such as the 32KB memory heap arena).
   This space is not written to the flash chip; it is allocated dynamically in RAM when the program initializes.

   The linker captures the exact relative boundaries of this uninitialized block by declaring two global anchor hooks: __bss_start and __bss_end.
   Our phymod_isolated_lib_init function reads these addresses at runtime to zero out the memory segment, guaranteeing that the static variables do not boot up containing random garbage RAM data.

   5. Aggressive Metadata Discarding (/DISCARD/)
   Standard toolchains inject substantial debug and runtime tracing infrastructure into object binaries
   (such as .eh_frame for C++ exception handling, .comment sections for compiler version logging, and .note fields).

   If left inside the binary layout, these components would distort the relative offset layout of the code segment.
   The /DISCARD/ block instructs the linker to completely strip these segments out of the final link pass,
   leaving a lean, pure-machine-code image optimized for bare-metal space constraints.
 */

#include "phymod_got_cookie.h"

OUTPUT_FORMAT("elf64-littleaarch64", "elf64-littleaarch64", "elf64-littleaarch64")
OUTPUT_ARCH(aarch64)

SECTIONS
{
	/* Virtual origin zero forces all address lookups to evaluate as raw byte offsets */
	. = 0x0;

	/* Execution text segment containing active driver machine instructions */
	.text : {
		/* Absolute boundary constraint placing the initialization pass at offset zero */
		*(.text.first)
		KEEP(*(.text))
		KEEP(*(.text.*))
	}
	. = ALIGN(8);

	/* Read-only structure segment tracking core architectural definitions */
	.rodata : {
		KEEP(*(.rodata))
		KEEP(*(.rodata.*))
	}
	. = ALIGN(8);

	/* Initialized global and static data structures holding layout state definitions */
	.data : {
		KEEP(*(.data))
		KEEP(*(.data.*))
	}
	. = ALIGN(8);

	/* Fortified global offset table providing isolated tracking pointer matrices */
	.got : {
		. = ALIGN(8);
		/* "GOTBEGIN" literal cookie used by the rebase scanner to map the table start */
		QUAD(PHYMOD_GOT_BEGIN_COOKIE)
		*(.got)
		*(.got.*)
		*(.got.plt)
		/* "GOT_END_" literal cookie marking the terminating boundary of relocation space */
		QUAD(PHYMOD_GOT_END_COOKIE)
	}
	. = ALIGN(8);

	/* Dynamic relocation records used to establish baseline position independence */
	.dynamic : {
		KEEP(*(.dynamic))
	}
	. = ALIGN(8);

	/* Runtime anchor symbol tracking the start of the clean RAM block variable space */
	__bss_start = .;

	/* Zero-initialized workspace arena housing the static local heap allocations */
	.bss : {
		KEEP(*(.bss))
		KEEP(*(.bss.*))
		*(COMMON)
	}
	. = ALIGN(8);
	/* Runtime anchor symbol providing the end marker for the baseline clearing pass */
	__bss_end = .;

	/* Aggressive stripping engine removing metadata to prevent displacement map distortion */
	/DISCARD/ : {
		*(.note*)
		*(.comment*)
		*(.hash*)
		*(.gnu*)
		*(.eh_frame*)
		*(.rela*)
	}
}
