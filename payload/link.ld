/*
 * link.ld — lays the payload out as one position-independent blob.
 * Everything, including .bss, becomes file-backed so that a plain
 * `objcopy -O binary` image is complete.
 */
OUTPUT_FORMAT("elf64-x86-64")
ENTRY(_start)
SECTIONS
{
	. = 0;
	.text : {
		*(.text.entry)
		*(.text .text.*)
	}
	.rodata : { *(.rodata .rodata.*) }
	.data : {
		*(.data .data.*)
		*(.bss .bss.*)
		*(COMMON)
		BYTE(0)
	}
	/DISCARD/ : { *(.comment) *(.note.*) *(.eh_frame*) *(.dynamic) *(.dynsym) *(.dynstr) *(.hash) *(.gnu.hash) *(.interp) }
}
