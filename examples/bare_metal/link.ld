/* FLASH_SIZE and RAM_SIZE come from the command line. Both boards have these addresses. */
MEMORY {
    FLASH (rx) : ORIGIN = 0x00000000, LENGTH = FLASH_SIZE
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = RAM_SIZE
}
ENTRY(reset)
SECTIONS {
    .text : { KEEP(*(.vectors)) *(.text .text.*) *(.rodata .rodata.*) . = ALIGN(4); } > FLASH
    .testdata : { *(.testdata) . = ALIGN(4); } > FLASH   /* messages to try; not part of the codec */
    .data : { _data_start = .; *(.data .data.*) . = ALIGN(4); _data_end = .; } > RAM AT > FLASH
    _data_load = LOADADDR(.data);
    .bss (NOLOAD) : { _bss_start = .; *(.bss .bss.*) *(COMMON) . = ALIGN(8); _bss_end = .; } > RAM
    _stack_bottom = .;
    _stack_top = ORIGIN(RAM) + LENGTH(RAM);
    ASSERT(_stack_top - _stack_bottom >= 2048, "no room for the stack")
    /* C++ code without exceptions still refers to these. */
    .ARM.exidx : { *(.ARM.exidx*) } > FLASH
    /* Constructors that run before main would need startup code, and hint at hidden costs. */
    .init_array : { KEEP(*(.init_array .init_array.*)) } > FLASH
    ASSERT(SIZEOF(.init_array) == 0, "something needs a constructor before main")
}
