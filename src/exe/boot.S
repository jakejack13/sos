#ifndef USER
.section ".text.boot"  // Make sure the linker puts this at the start of the kernel image

.global _start  // Execution starts here

_start:
    // Check processor ID is zero (executing on main core), else hang
    mrs     x1, mpidr_el1
    and     x1, x1, #3
    cbz     x1, 2f
    // We're not on the main core, so hang in an infinite wait loop
1:  wfe
    b       1b
2:  // We're on the main core!

    // The Raspberry Pi starts us at EL2, the level for hypervisors. Kernels run at EL1
    mrs     x1, CurrentEL
    cmp     x1, #(2 << 2)
    b.ne    5f
    mov     x1, #(1 << 31)          // EL1 runs 64-bit code
    msr     hcr_el2, x1
    mov     x1, #3                  // EL1 can use the timer
    msr     cnthctl_el2, x1
    ldr     x1, =0x30D00818         // MMU off until vm_init, caches off, stack alignment checks on
    msr     sctlr_el1, x1
    mov     x1, #0x3C4              // EL1 using SP_EL0, with all interrupts masked
    msr     spsr_el2, x1
    adr     x1, 5f
    msr     elr_el2, x1
    eret
5:  msr     spsel, #0               // SP_EL1 is only for exceptions
    msr     cntkctl_el1, xzr        // Programs cannot use the timer
    msr     pmuserenr_el0, xzr      // or the performance counters
    msr     cpacr_el1, xzr          // or floating point registers, which sos does not save

    // Set stack to start below our code
    ldr     x1, =_start
    mov     sp, x1

    // Clean the BSS section
    ldr     x1, =__bss_start     // Start address
    ldr     w2, =__bss_size      // Size of the section
3:  cbz     w2, 4f               // Quit loop if zero
    str     xzr, [x1], #8
    sub     w2, w2, #1
    cbnz    w2, 3b               // Loop if non-zero

    // Jump to our main() routine in C (make sure it doesn't return)
4:  bl      main
    // In case it does return, halt the master core too
    msr     daifset, #0xf
    b       1b

#endif

#ifdef __linux__
    .section .note.GNU-stack,"",%progbits
#endif
