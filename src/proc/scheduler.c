#include "proc/scheduler.h"
#include "proc/context.h"

#include "alloc/vm.h"
#include "interrupt/exception.h"
#include "interrupt/interrupt.h"
#include "lib/queue.h"
#include "proc/loader.h"
#include "stdlib/stdalloc.h"
#include "alloc/heapalloc.h"
#include "stdlib/stdstr.h"

/** The kernel process */
static struct process kernel_proc;
/** The heap for the nodes of the queues below. Processes can be interrupted while they are changing their own heap,
 * so the queues cannot share the heap of any process, including the kernel's */
static struct heap_state queue_heap;
/** The FIFO queue of runnable processes */
static struct queue runnable;
/** The set of processes currently waiting on another process to finish */
static struct queue waiting;
/** The set of processes that have terminated but have not been waited for */
static struct queue terminated;
/** The process that is currently running */
static struct process *current;
/** The process that runs in the foreground, or NULL if there is none */
static struct process *foreground;
/** Whether the current process has used up its turn */
static bool switch_due;

// Interrupts must be disabled while using any of the above, since they can switch to another process

void scheduler_init() {
    queue_init(&runnable);
    queue_init(&waiting);
    queue_init(&terminated);
    memset(&queue_heap, 0, sizeof(struct heap_state));
    heap_init(&queue_heap);
    switch_due = false;
    foreground = NULL;
    kernel_proc.pid = 0;
    memset(&kernel_proc.heap, 0, sizeof(struct heap_state));
    heap_init(&kernel_proc.heap);
    current_heap = &kernel_proc.heap;
    current = &kernel_proc;
}

/** Makes the given process the current one, along with its memory */
static void set_current(struct process *proc) {
    current = proc;
    current_heap = &proc->heap;
    switch_due = false;
#ifndef USER
    exception_set_stack(proc->stack_start);
    vm_switch(proc->space);
#endif
}

/** Switches to the given process, saving the current one */
static void switch_to(struct process *next) {
    struct process *previous = current;
    set_current(next);
    ctx_switch(&previous->sp, next->sp);
}

/** Frees the terminated process with the given pid and stores its exit code.
 * Returns false if there is no such process */
static bool reap(pid_t pid, int *code) {
    bool found = false;
    size_t num_terminated = queue_size(&terminated);
    for (size_t i = 0; i < num_terminated; i++) {
        struct process *proc = queue_dequeue(&terminated);
        if (proc->pid == pid) {
            *code = proc->exit_code;
            loader_free(proc);
            found = true;
        } else {
            queue_enqueue(&terminated, proc);
        }
    }
    return found;
}

/** Frees all detached processes that have terminated */
static void reap_detached() {
    size_t num_terminated = queue_size(&terminated);
    for (size_t i = 0; i < num_terminated; i++) {
        struct process *proc = queue_dequeue(&terminated);
        if (proc->detached) {
            loader_free(proc);
        } else {
            queue_enqueue(&terminated, proc);
        }
    }
}

void scheduler_exit(int code) {
    interrupt_disable(); // for good, as this process never runs again
    current_heap = &queue_heap;
    if (current == foreground) foreground = NULL;
    current->exit_code = code;
    queue_enqueue(&terminated, current);
    size_t num_waiting = queue_size(&waiting);
    for (size_t i = 0; i < num_waiting; i++) {
        struct process *proc = queue_dequeue(&waiting);
        if (proc->waiting == current->pid) {
            queue_enqueue(&runnable, proc);
        } else {
            queue_enqueue(&waiting, proc);
        }
    }
    switch_to(queue_dequeue(&runnable));
}

void ctx_entry() {
    // The scheduler disabled interrupts before switching to this process
#ifdef USER
    interrupt_enable();
    int code = (current->program->main)(current->argc, current->argv);
    scheduler_exit(code);
#else
    unsigned long entry = current->program->image->entry;
    exception_enter_program(entry, current->program_sp, current->argc, (unsigned long) current->argv);
#endif
}

struct process *scheduler_current() {
    return current;
}

static pid_t spawn(struct program *p, int argc, char **argv, bool in_foreground) {
    bool enabled = interrupt_disable();
    current_heap = &queue_heap;
    reap_detached();
    struct process *proc = loader_spawn(p, argc, argv);
    if (proc == NULL) {
        current_heap = &current->heap;
        interrupt_restore(enabled);
        return 0;
    }
    // The process may be gone by the time this one runs again
    pid_t pid = proc->pid;
    if (in_foreground) foreground = proc;

    queue_enqueue(&runnable, current);
    struct process *previous = current;
    set_current(proc);
    ctx_start(&previous->sp, proc->sp);
    interrupt_restore(enabled);
    return pid;
}

pid_t scheduler_spawn(struct program *p, int argc, char **argv) {
    return spawn(p, argc, argv, false);
}

pid_t scheduler_spawn_foreground(struct program *p, int argc, char **argv) {
    return spawn(p, argc, argv, true);
}

bool scheduler_interrupt_foreground() {
    if (foreground == NULL) return false;
    // A waiting process only runs again once the one it waits for has ended, so that one must end too
    struct process *proc = foreground;
    while (proc != NULL && !proc->interrupted) {
        proc->interrupted = true;
        proc = get_process(proc->waiting);
    }
    return true;
}

unsigned int scheduler_wait(pid_t pid) {
    int code = -1;
    bool enabled = interrupt_disable();
    current_heap = &queue_heap;
    if (!reap(pid, &code) && pid != current->pid && get_process(pid) != NULL) {
        struct process *next = queue_dequeue(&runnable);
        if (next != NULL) {
            current->waiting = pid;
            queue_enqueue(&waiting, current);
            switch_to(next);
            current->waiting = 0;
            current_heap = &queue_heap;
            reap(pid, &code);
        }
    }
    current_heap = &current->heap;
    interrupt_restore(enabled);
    return code;
}

void scheduler_detach(pid_t pid) {
    bool enabled = interrupt_disable();
    struct process *proc = get_process(pid);
    if (proc != NULL) proc->detached = true;
    interrupt_restore(enabled);
}

void scheduler_tick() {
    switch_due = true;
}

void scheduler_switch_if_due() {
    if (switch_due && !queue_empty(&runnable)) {
        current_heap = &queue_heap;
        queue_enqueue(&runnable, current);
        switch_to(queue_dequeue(&runnable));
    }
    // Checked last, as it may have happened while the other processes ran
    if (current->interrupted) scheduler_exit(INTERRUPTED_EXIT_CODE);
}

void scheduler_yield() {
    bool enabled = interrupt_disable();
    if (queue_empty(&runnable)) {
        interrupt_wait();
    } else {
        switch_due = true;
        scheduler_switch_if_due();
    }
    interrupt_restore(enabled);
}
