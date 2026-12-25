/* psram1.ld - a program that runs from PSRAM at 0x00100000 (not from SRAM, which the cache eats).
 * Build: make NAME=cache_psram LDSCRIPT=psram1.ld      (produces cache_psram.bin, no upload) */
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)

IMAGE_START = 0x00100000;
ENTRY(_start)
SECTIONS {
	. = IMAGE_START;
	__image_start = .;
	.text : {
		*(.text._start) *(.text .text.*)
		*(.rodata .rodata.* .gnu.linkonce.r.*)
		*(.data .data.* .gnu.linkonce.d.*)
		. = ALIGN(4);
	}
	.bss : {
		__bss_start = .;
		*(.bss .bss.* .gnu.linkonce.b.*)
		*(COMMON)
		. = ALIGN(4);
		__bss_end = .;
	}
	ASSERT(__bss_end < 0x00110000, "image too big for its slot (test buffers start at 0x00110000)")
	.junk : { *(.shstrtab) }
	/DISCARD/ : { *(*) }
}
