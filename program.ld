/* The layout of a program's image, which the loader maps at these same addresses. See include/program/image.h */
SECTIONS
{
    . = 0x80010000; /* PROGRAM_STACK_END in include/alloc/vm.h */
    .text : { KEEP(*(.text.start)) *(.text .text.*) . = ALIGN(4096); }
    __code_end = .;
    .rodata : { *(.rodata .rodata.*) . = ALIGN(4096); }
    __constants_end = .;
    .data : { *(.data .data.*) . = ALIGN(4096); }
    __data_end = .;
    .bss (NOLOAD) : { *(.bss .bss.*) *(COMMON) . = ALIGN(4096); }
    __zeros_end = .;
    ASSERT(. <= 0x90000000, "the program is too large") /* PROGRAM_HEAP_START */

    /DISCARD/ : { *(.comment) *(.gnu*) *(.note*) *(.eh_frame*) }
}
