/* The start of every program's image. Must match struct program_image */
    .section .text.start, "ax"
    .global _start
_start:
    .quad _start
    .quad program_start
    .quad __code_end
    .quad __constants_end
    .quad __data_end
    .quad __zeros_end

    .section .note.GNU-stack,"",%progbits
