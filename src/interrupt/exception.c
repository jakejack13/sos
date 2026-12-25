#include "interrupt/exception.h"

#ifndef USER

#include "proc/scheduler.h"
#include "stdlib/stdio.h"

/** The exit code of a process that crashed */
#define CRASH_EXIT_CODE -1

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

_Static_assert(sizeof(struct exception_frame) == 288, "vectors.S must be changed too");

/** The kinds of exceptions, in the order of the vector table. The table repeats these for exceptions
 * that are raised while handling another one, and for less privileged code, which sos does not have */
enum exception_kind {
    KIND_SYNC = 0,
    KIND_IRQ = 1,
    KIND_FIQ = 2,
    KIND_SERROR = 3,
};

/** The causes of synchronous exceptions, from the top bits of the syndrome */
enum exception_class {
    CLASS_UNKNOWN           = 0x00,
    CLASS_ILLEGAL_STATE     = 0x0E,
    CLASS_INSTRUCTION_ABORT = 0x21,
    CLASS_PC_ALIGNMENT      = 0x22,
    CLASS_DATA_ABORT        = 0x25,
    CLASS_SP_ALIGNMENT      = 0x26,
    CLASS_BREAKPOINT        = 0x3C,
};

/** Set in the processor state if interrupts were disabled */
#define PSTATE_INTERRUPTS_DISABLED (1 << 7)

/** The fault status of a data abort caused by the alignment of the address */
#define FAULT_ALIGNMENT 0x21

static unsigned int get_class(struct exception_frame *frame) {
    return (frame->esr >> 26) & 0x3F;
}

/** Returns a description of what went wrong */
static const char *describe(struct exception_frame *frame, unsigned int kind) {
    if (kind == KIND_IRQ || kind == KIND_FIQ) return "unexpected interrupt";
    if (kind == KIND_SERROR) return "system error, likely from accessing a bad address";
    switch (get_class(frame)) {
        case CLASS_UNKNOWN: return "invalid instruction";
        case CLASS_ILLEGAL_STATE: return "invalid processor state";
        case CLASS_INSTRUCTION_ABORT: return "jumped to a bad address";
        case CLASS_PC_ALIGNMENT: return "jumped to a misaligned address";
        case CLASS_DATA_ABORT: {
            bool write = frame->esr & (1 << 6);
            if ((frame->esr & 0x3F) == FAULT_ALIGNMENT) {
                return write ? "wrote to a misaligned address" : "read from a misaligned address";
            }
            return write ? "wrote to a bad address" : "read from a bad address";
        }
        case CLASS_SP_ALIGNMENT: return "misaligned stack pointer";
        case CLASS_BREAKPOINT: return "hit a breakpoint";
        default: return "unknown exception";
    }
}

/** Returns whether the frame has the address that could not be accessed */
static bool has_address(struct exception_frame *frame, unsigned int kind) {
    if (kind != KIND_SYNC) return false;
    switch (get_class(frame)) {
        case CLASS_PC_ALIGNMENT: return true;
        case CLASS_INSTRUCTION_ABORT:
        case CLASS_DATA_ABORT: return !(frame->esr & (1 << 10)); // set if the address is not known
        default: return false;
    }
}

static void print_register(const char *name, unsigned long value) {
    prints(name);
    prints("0x");
    printn(value, 16);
    prints("\n");
}

static void halt() {
    prints("System halted\n");
    while (1) __asm__ volatile("wfe");
}

/** Ends the process that crashed. Runs as that process, on its own stack */
static void end_process() {
    scheduler_exit(CRASH_EXIT_CODE);
}

/** Called by vectors.S. Prints what happened, then either changes the frame to end the process or halts */
void exception_handle(struct exception_frame *frame, unsigned int vector) {
    static bool handling = false;
    if (handling) {
        prints("\nCrashed while reporting a crash\n");
        halt();
    }
    handling = true;

    struct process *proc = scheduler_current();
    unsigned int kind = vector % 4;
    prints("\n");
    if (proc->pid == 0) {
        prints("The kernel");
    } else {
        prints(proc->program->name);
        prints(" (process ");
        printn(proc->pid, 10);
        prints(")");
    }
    prints(" crashed: ");
    prints(describe(frame, kind));
    prints("\n");
    if (has_address(frame, kind)) print_register("  address:     ", frame->far);
    print_register("  instruction: ", frame->pc);
    print_register("  called from: ", frame->x[30]);
    print_register("  stack:       ", frame->sp);
    print_register("  syndrome:    ", frame->esr);

    // Interrupts are only disabled while changing data that all processes share, so it may be broken now
    if (proc->pid == 0 || (frame->pstate & PSTATE_INTERRUPTS_DISABLED)) halt();
    // What is on the stack no longer matters, and the stack pointer may be bad
    frame->sp = (unsigned long) proc->stack_start;
    frame->pc = (unsigned long) end_process;
    handling = false;
}

#endif
