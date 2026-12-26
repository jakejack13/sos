#include "interrupt/exception.h"

#ifndef USER

#include "interrupt/interrupt.h"
#include "interrupt/syscall.h"
#include "proc/scheduler.h"
#include "stdlib/stdio.h"
#include "stdlib/stdstr.h"

/** The exit code of a process that crashed */
#define CRASH_EXIT_CODE -1

_Static_assert(sizeof(struct exception_frame) == 288, "vectors.S must be changed too");

/** The kinds of exceptions, in the order of the vector table. The table repeats these for exceptions
 * that are raised while handling another one, and for programs */
enum exception_kind {
    KIND_SYNC = 0,
    KIND_IRQ = 1,
    KIND_FIQ = 2,
    KIND_SERROR = 3,
};

/** The causes of synchronous exceptions, from the top bits of the syndrome */
enum exception_class {
    CLASS_UNKNOWN           = 0x00,
    CLASS_WAIT              = 0x01,
    CLASS_FLOATING_POINT    = 0x07,
    CLASS_ILLEGAL_STATE     = 0x0E,
    CLASS_SYSCALL           = 0x15,
    CLASS_SYSTEM_REGISTER   = 0x18,
    CLASS_PROGRAM_INSTRUCTION_ABORT = 0x20,
    CLASS_INSTRUCTION_ABORT = 0x21,
    CLASS_PC_ALIGNMENT      = 0x22,
    CLASS_PROGRAM_DATA_ABORT = 0x24,
    CLASS_DATA_ABORT        = 0x25,
    CLASS_SP_ALIGNMENT      = 0x26,
    CLASS_BREAKPOINT        = 0x3C,
};

/** The processor state in which programs start: unprivileged, with interrupts enabled but debug exceptions
 * and fast interrupts, which sos does not use, disabled */
#define PSTATE_PROGRAM 0x240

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
        case CLASS_WAIT:
        case CLASS_SYSTEM_REGISTER: return "used an instruction that only the kernel can use";
        case CLASS_FLOATING_POINT: return "used floating point registers";
        case CLASS_SYSCALL: return "gave the kernel a bad address";
        case CLASS_ILLEGAL_STATE: return "invalid processor state";
        case CLASS_PROGRAM_INSTRUCTION_ABORT:
        case CLASS_INSTRUCTION_ABORT: return "jumped to a bad address";
        case CLASS_PC_ALIGNMENT: return "jumped to a misaligned address";
        case CLASS_PROGRAM_DATA_ABORT:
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
        case CLASS_SYSCALL:
        case CLASS_PC_ALIGNMENT: return true;
        case CLASS_PROGRAM_INSTRUCTION_ABORT:
        case CLASS_INSTRUCTION_ABORT:
        case CLASS_PROGRAM_DATA_ABORT:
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

/** Prints what happened to the program of the process, or to the kernel if it is NULL */
static void report(struct process *proc, struct exception_frame *frame, unsigned int kind) {
    prints("\n");
    if (proc == NULL) {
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
}

/** Called by vectors.S when the kernel crashes. Nothing it was doing can be trusted, so this never returns */
void exception_handle_kernel(struct exception_frame *frame, unsigned int kind) {
    static bool handling = false;
    if (handling) {
        prints("\nCrashed while reporting a crash\n");
        halt();
    }
    handling = true;
    report(NULL, frame, kind);
    halt();
}

/** Called by vectors.S when a program is interrupted, makes a system call or crashes. Runs on the kernel stack
 * of its process with interrupts disabled. The program carries on from the frame if this returns */
void exception_handle_program(struct exception_frame *frame, unsigned int kind) {
    if (kind == KIND_IRQ) {
        interrupt_handle();
        return;
    }
    if (kind == KIND_SYNC && get_class(frame) == CLASS_SYSCALL) {
        interrupt_enable(); // some calls take long
        bool ok = syscall_handle(frame);
        interrupt_disable();
        if (ok) return;
    }
    report(scheduler_current(), frame, kind);
    scheduler_exit(CRASH_EXIT_CODE);
}

void exception_set_stack(void *stack) {
    __asm__ volatile("msr tpidr_el1, %0" :: "r"(stack));
}

/** Loads all registers from the frame and carries on from there. In vectors.S */
void exception_return(struct exception_frame *frame);

void exception_enter_program(unsigned long entry, unsigned long sp, int argc, unsigned long argv) {
    // All other registers are zero, so that nothing from the kernel leaks into the program
    struct exception_frame frame;
    memset(&frame, 0, sizeof(frame));
    frame.x[0] = argc;
    frame.x[1] = argv;
    frame.sp = sp;
    frame.pc = entry;
    frame.pstate = PSTATE_PROGRAM;
    exception_return(&frame);
}

#endif
