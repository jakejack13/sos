/** Handling of exceptions, which the processor raises when it cannot carry on with the running code */

#ifndef _EXCEPTION_H_
#define _EXCEPTION_H_

/** The state of the processor when the exception was raised. vectors.S depends on the layout */
struct exception_frame {
    /** The general purpose registers x0 to x30 */
    unsigned long x[31];
    /** The stack pointer */
    unsigned long sp;
    /** The address of the instruction to return to */
    unsigned long pc;
    /** The processor state to return to */
    unsigned long pstate;
    /** The exception syndrome, which holds the cause of the exception */
    unsigned long esr;
    /** The address that could not be accessed, if that was the cause */
    unsigned long far;
};

/** Starts catching exceptions. Until then, a crash hangs the system without a message */
void exception_init();

/** Sets the end of the kernel stack to use for exceptions and interrupts that arrive while a program runs */
void exception_set_stack(void *stack);

/** Starts running a program with the given entrypoint, stack and arguments. Interrupts must be disabled, and
 * are enabled in the program. Never returns, but what was on the kernel stack is overwritten */
void exception_enter_program(unsigned long entry, unsigned long sp, int argc, unsigned long argv);

#endif //_EXCEPTION_H_
