/* The images of the programs, which `make kernel` builds first. They end up in the kernel's constants */
#ifndef USER
.macro image name
    .balign 4096            /* Programs get access to whole pages */
    .global \name\()_image
\name\()_image:
    .incbin "build/programs/\name\().bin"
.endm

    .section .rodata.images, "a"
    image helloworld
    image echo
    image crash
    image memtest
    image spin
    image uptime
#endif

#ifdef __linux__
    .section .note.GNU-stack,"",%progbits
#endif
