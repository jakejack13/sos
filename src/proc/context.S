/* macOS puts an underscore in front of C symbols, Linux and the kernel do not */
#ifdef __APPLE__
#define SYMBOL(name) _##name
#else
#define SYMBOL(name) name
#endif

    .text
    .global SYMBOL(ctx_start), SYMBOL(ctx_switch)

#if defined(__x86_64__)
/* old_sp = rdi, new_sp = rsi. The return address is already on the stack */

.macro save_context
    pushq %rbp
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp, (%rdi)       /* Save the current stack pointer */
.endm

    .balign 16
SYMBOL(ctx_start):
    save_context
    movq %rsi, %rsp         /* Switch to the new stack */
    xorl %ebp, %ebp         /* There is no caller's frame */
    call SYMBOL(ctx_entry)  /* Never returns */
    ud2

    .balign 16
SYMBOL(ctx_switch):
    save_context
    movq %rsi, %rsp         /* Switch to the new stack */
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbx
    popq %rbp
    ret

#elif defined(__aarch64__)
/* old_sp = x0, new_sp = x1 */

.macro save_context
    sub sp, sp, #160
    stp x29, x30, [sp]      /* Frame pointer and return address */
    stp x19, x20, [sp, #16]
    stp x21, x22, [sp, #32]
    stp x23, x24, [sp, #48]
    stp x25, x26, [sp, #64]
    stp x27, x28, [sp, #80]
#ifdef USER                 /* The kernel does not use floating point registers */
    stp d8, d9, [sp, #96]
    stp d10, d11, [sp, #112]
    stp d12, d13, [sp, #128]
    stp d14, d15, [sp, #144]
#endif
    mov x9, sp
    str x9, [x0]            /* Save the current stack pointer */
.endm

    .balign 4
SYMBOL(ctx_start):
    save_context
    mov sp, x1              /* Switch to the new stack */
    mov x29, xzr            /* There is no caller's frame */
    mov x30, xzr
    bl SYMBOL(ctx_entry)    /* Never returns */
    brk #0

    .balign 4
SYMBOL(ctx_switch):
    save_context
    mov sp, x1              /* Switch to the new stack */
    ldp x29, x30, [sp]
    ldp x19, x20, [sp, #16]
    ldp x21, x22, [sp, #32]
    ldp x23, x24, [sp, #48]
    ldp x25, x26, [sp, #64]
    ldp x27, x28, [sp, #80]
#ifdef USER
    ldp d8, d9, [sp, #96]
    ldp d10, d11, [sp, #112]
    ldp d12, d13, [sp, #128]
    ldp d14, d15, [sp, #144]
#endif
    add sp, sp, #160
    ret
#else
    #error Unsupported architecture
#endif

#ifdef __linux__
    .section .note.GNU-stack,"",%progbits
#endif
