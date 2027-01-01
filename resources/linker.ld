ENTRY(_start)

KERNEL_ORIGIN = 0xFFFFFFFF80000000;

SECTIONS {
	. = KERNEL_ORIGIN;

	.text : ALIGN(16) {
		*(.text.entry)
		*(.text*)
	}

	.init_array : ALIGN(8) {
		__init_array_start = .;
		KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
		KEEP(*(.init_array))
		__init_array_end = .;
	}

	.rodata : ALIGN(16) { *(.rodata*) }
	.data   : ALIGN(16) { *(.data*) }

	.bss : ALIGN(16) {
		__bss_start = .;
		*(.bss*)
		*(COMMON)
		__bss_end = .;
	}
}

