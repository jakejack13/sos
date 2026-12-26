#ifndef USER
/* The size of struct exception_frame, which must stay a multiple of 16 */
#define FRAME_SIZE 288

#define EXCEPTION_STACK_SIZE 8192

/* Each entry of the table has room for 32 instructions. The stack pointer is that of the exception stack,
 * so this works even if the code that was interrupted broke its own */
.macro vector kind
    .balign 128
    sub sp, sp, #FRAME_SIZE
    stp x0, x1, [sp]
    mov x1, #\kind
    b exception_entry
.endm

/* Saves all registers in the frame at sp, except for the stack pointer and the first two */
.macro save_registers
    stp x2, x3, [sp, #16]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    stp x8, x9, [sp, #64]
    stp x10, x11, [sp, #80]
    stp x12, x13, [sp, #96]
    stp x14, x15, [sp, #112]
    stp x16, x17, [sp, #128]
    stp x18, x19, [sp, #144]
    stp x20, x21, [sp, #160]
    stp x22, x23, [sp, #176]
    stp x24, x25, [sp, #192]
    stp x26, x27, [sp, #208]
    stp x28, x29, [sp, #224]
    str x30, [sp, #240]
    mrs x2, elr_el1
    mrs x3, spsr_el1
    stp x2, x3, [sp, #256]
    mrs x2, esr_el1
    mrs x3, far_el1
    stp x2, x3, [sp, #272]
.endm

/* Programs have their own stack, which the kernel cannot rely on. This switches to the kernel stack of the
 * process, which is empty while its program runs. Unlike the exception stack, that lets another process run
 * before this one is resumed */
.macro program_vector kind
    .balign 128
    stp x0, x1, [sp, #-16]!
    mrs x0, tpidr_el1       /* From exception_set_stack */
    sub x0, x0, #FRAME_SIZE
    mrs x1, sp_el0
    str x1, [x0, #248]
    msr sp_el0, x0
    ldp x0, x1, [sp], #16
    msr spsel, #0
    stp x0, x1, [sp]
    mov x1, #\kind
    b program_entry
.endm

/* Interrupts resume the code they interrupted, so they use its stack. Unlike the exception stack, that
 * lets another process run before this one is resumed */
.macro interrupt_vector
    .balign 128
    msr spsel, #0
    b interrupt_entry
.endm

    .text
    .global exception_init
exception_init:
    ldr x0, =vectors
    msr vbar_el1, x0
    /* Normal code uses SP_EL0, which leaves SP_EL1 for exceptions */
    mov x0, sp
    msr spsel, #1
    ldr x1, =exception_stack_top
    mov sp, x1
    msr spsel, #0
    mov sp, x0
    isb
    msr daifclr, #4         /* Report system errors */
    ret

    .balign 2048
vectors:
    vector 0
    interrupt_vector
    vector 2
    vector 3
    /* While the exception stack is in use */
    .irp kind, 0, 1, 2, 3
    vector \kind
    .endr
    /* While a program runs */
    .irp kind, 0, 1, 2, 3
    program_vector \kind
    .endr
    /* While a 32-bit program runs, which sos never starts */
    .irp kind, 0, 1, 2, 3
    program_vector \kind
    .endr

/* The frame has been allocated, x0 and x1 have been saved and x1 is the kind of exception */
exception_entry:
    save_registers
    mrs x2, sp_el0
    str x2, [sp, #248]
    mov x0, sp
    bl exception_handle_kernel  /* Never returns */

/* The same, but on the kernel stack of the process and with the stack pointer saved too */
program_entry:
    save_registers
    mov x0, sp
    mov x29, xzr            /* There is no caller's frame */
    bl exception_handle_program
    mov x0, sp

/* Also starts new programs. x0 is the frame, and interrupts are disabled */
    .global exception_return
exception_return:
    msr spsel, #1           /* SP_EL0 is about to be the program's */
    ldp x2, x3, [x0, #256]
    msr elr_el1, x2
    msr spsr_el1, x3
    ldp x30, x2, [x0, #240]
    msr sp_el0, x2
    ldp x28, x29, [x0, #224]
    ldp x26, x27, [x0, #208]
    ldp x24, x25, [x0, #192]
    ldp x22, x23, [x0, #176]
    ldp x20, x21, [x0, #160]
    ldp x18, x19, [x0, #144]
    ldp x16, x17, [x0, #128]
    ldp x14, x15, [x0, #112]
    ldp x12, x13, [x0, #96]
    ldp x10, x11, [x0, #80]
    ldp x8, x9, [x0, #64]
    ldp x6, x7, [x0, #48]
    ldp x4, x5, [x0, #32]
    ldp x2, x3, [x0, #16]
    ldp x0, x1, [x0]
    eret

/* Only saves the registers that C functions may change */
interrupt_entry:
    sub sp, sp, #176
    stp x0, x1, [sp]
    stp x2, x3, [sp, #16]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    stp x8, x9, [sp, #64]
    stp x10, x11, [sp, #80]
    stp x12, x13, [sp, #96]
    stp x14, x15, [sp, #112]
    stp x16, x17, [sp, #128]
    stp x18, x30, [sp, #144]
    mrs x0, elr_el1
    mrs x1, spsr_el1
    stp x0, x1, [sp, #160]
    bl interrupt_handle
    ldp x0, x1, [sp, #160]
    msr elr_el1, x0
    msr spsr_el1, x1
    ldp x18, x30, [sp, #144]
    ldp x16, x17, [sp, #128]
    ldp x14, x15, [sp, #112]
    ldp x12, x13, [sp, #96]
    ldp x10, x11, [sp, #80]
    ldp x8, x9, [sp, #64]
    ldp x6, x7, [sp, #48]
    ldp x4, x5, [sp, #32]
    ldp x2, x3, [sp, #16]
    ldp x0, x1, [sp]
    add sp, sp, #176
    eret

    .bss
    .balign 16
    .skip EXCEPTION_STACK_SIZE
exception_stack_top:
#endif

#ifdef __linux__
    .section .note.GNU-stack,"",%progbits
#endif
