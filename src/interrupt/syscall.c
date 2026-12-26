#include "interrupt/syscall.h"

#ifndef USER

#include "alloc/pagealloc.h"
#include "alloc/vm.h"
#include "interrupt/interrupt.h"
#include "interrupt/timer.h"
#include "proc/scheduler.h"
#include "program/syscall.h"
#include "stdlib/stdio.h"
#include "stdlib/stdstr.h"

/** Prints characters that do not end with a null terminator */
static void print(const char *s, size_t length) {
    char part[65];
    while (length > 0) {
        size_t size = length < sizeof(part) - 1 ? length : sizeof(part) - 1;
        memcpy(part, s, size);
        part[size] = '\0';
        prints(part);
        s += size;
        length -= size;
    }
}

/** Adds a page to the end of the current program's heap and returns its address, or 0 if there is no room */
static unsigned long add_page() {
    struct process *proc = scheduler_current();
    unsigned long address = proc->program_heap_end;
    if (address == PROGRAM_HEAP_END) return 0;
    bool enabled = interrupt_disable(); // the page would be lost if the process was ended halfway
    bool added = vm_add_page(proc->space, address) != NULL;
    if (added) proc->program_heap_end += PAGE_SIZE;
    interrupt_restore(enabled);
    return added ? address : 0;
}

/** Checks an address from the program. If it is bad, stores it in the frame and returns false */
static bool check(struct exception_frame *frame, unsigned long address, size_t size, bool write) {
    if (vm_program_can_access(address, size, write)) return true;
    frame->far = address;
    return false;
}

bool syscall_handle(struct exception_frame *frame) {
    unsigned long a = frame->x[0];
    size_t size = frame->x[1];
    unsigned long result = 0;
    switch (frame->x[8]) {
        case SYSCALL_EXIT:
            scheduler_exit(a);
            break;
        case SYSCALL_PRINT:
            if (!check(frame, a, size, false)) return false;
            print((const char *) a, size);
            break;
        case SYSCALL_PRINT_CHAR:
            printc(a);
            break;
        case SYSCALL_GET_LINE:
            if (!check(frame, a, size, true)) return false;
            result = gets((char *) a, size);
            break;
        case SYSCALL_GET_CHAR:
            result = getc();
            break;
        case SYSCALL_ADD_PAGE:
            result = add_page();
            break;
        case SYSCALL_TICKS:
            result = timer_ticks();
            break;
        default:
            result = -1; // there is no such call
    }
    frame->x[0] = result;
    return true;
}

#endif
