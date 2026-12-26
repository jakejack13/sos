#include "proc/loader.h"

#include "alloc/pagealloc.h"
#include "alloc/heapalloc.h"
#include "alloc/vm.h"
#include "stdlib/stdstr.h"

/** The maximum number of processes that can run on the system */
#define MAX_PROCS 1024

/** The unique processes that are running on the system */
static struct process processes[MAX_PROCS];
/** The current number of running processes */
static unsigned int curr_num_proc = 0;

/** Returns the index of an empty process or -1 if not found */
static int find_empty_proc() {
    if (curr_num_proc == MAX_PROCS) return -1;
    for (int i = 1; i < MAX_PROCS; i++) {
        if (processes[i].pid == 0) return i;
    }
    return -1;
}

/** Returns the size of the command line arguments and the array that points to them */
static size_t args_size(int argc, char **argv) {
    size_t size = argc * sizeof(char *);
    for (int i = 0; i < argc; i++) size += strlen(argv[i]) + 1;
    return size;
}

/** Copies the command line arguments to memory that the program will see at the given address */
static void copy_args(struct process *proc, char **argv, void *memory, unsigned long address) {
    unsigned long *pointers = memory;
    size_t used = proc->argc * sizeof(char *);
    for (int i = 0; i < proc->argc; i++) {
        size_t length = strlen(argv[i]) + 1;
        memcpy((char *) memory + used, argv[i], length);
        pointers[i] = address + used;
        used += length;
    }
    proc->argv = (char **) address;
}

#ifdef USER

/** Gives the process the memory that its program needs. Returns false if there is not enough */
static bool load(struct process *proc, char **argv) {
    heap_init(&proc->heap);
    if (argv == NULL) return true;
    void *memory = heap_malloc(&proc->heap, args_size(proc->argc, argv));
    if (memory == NULL) return proc->argc == 0;
    copy_args(proc, argv, memory, (unsigned long) memory);
    return true;
}

/** Frees the memory that the program used */
static void unload(struct process *proc) {
    heap_done(&proc->heap);
}

#else

/** Gives the process its own copy of the program's data and lets it use the shared code and constants.
 * Returns false if there is not enough memory */
static bool load_image(struct process *proc) {
    const struct program_image *image = proc->program->image;
    const char *page = (const char *) image;
    for (unsigned long address = image->start; address < image->zeros_end; address += PAGE_SIZE) {
        if (address < image->constants_end) {
            if (!vm_share_page(proc->space, address, page, address < image->code_end)) return false;
        } else {
            void *copy = vm_add_page(proc->space, address);
            if (copy == NULL) return false;
            if (address < image->data_end) memcpy(copy, page, PAGE_SIZE);
        }
        page += PAGE_SIZE;
    }
    return true;
}

/** Gives the process a stack for the program, with the arguments at the start of it.
 * Returns false if there is not enough memory or if the arguments do not fit in a page */
static bool load_stack(struct process *proc, char **argv) {
    char *page = NULL;
    for (unsigned long offset = PROGRAM_STACK_SIZE; offset > 0; offset -= PAGE_SIZE) {
        page = vm_add_page(proc->space, PROGRAM_STACK_END - offset);
        if (page == NULL) return false;
    }
    proc->program_sp = PROGRAM_STACK_END;
    if (argv == NULL) return true;

    size_t size = (args_size(proc->argc, argv) + 15) / 16 * 16; // stacks must stay aligned to 16 bytes
    if (size > PAGE_SIZE) return false;
    proc->program_sp -= size;
    copy_args(proc, argv, page + PAGE_SIZE - size, proc->program_sp); // page is the last one
    return true;
}

/** Gives the process the memory that its program needs. Returns false if there is not enough */
static bool load(struct process *proc, char **argv) {
    proc->program_heap_end = PROGRAM_HEAP_START;
    proc->space = vm_create();
    return proc->space != NULL && load_image(proc) && load_stack(proc, argv);
}

/** Frees the memory that the program used */
static void unload(struct process *proc) {
    if (proc->space != NULL) vm_free(proc->space);
    proc->space = NULL;
}

#endif

struct process *loader_spawn(struct program *p, int argc, char **argv) {
    int pid = find_empty_proc();
    if (pid == -1) return NULL;

    char *stack = page_alloc();
    if (stack == NULL) return NULL;

    struct process *proc = &processes[pid];
    proc->pid = pid;
    proc->program = p;
    proc->argc = argc;
    proc->argv = NULL;
    proc->stack_start = stack + PAGE_SIZE;
    proc->stack_size = PAGE_SIZE;
    proc->sp = proc->stack_start;
    proc->waiting = 0;
    proc->exit_code = 0;
    proc->detached = false;
    proc->interrupted = false;
    memset(&proc->heap, 0, sizeof(struct heap_state));
    curr_num_proc++;

    if (!load(proc, argv)) {
        loader_free(proc);
        return NULL;
    }

    return proc;
}

struct process *get_process(pid_t pid) {
    struct process *proc = &processes[pid];
    if (proc->pid == 0) return NULL;
    return proc;
}

void loader_free(struct process *p) {
    unload(p);
    page_free((char *) p->stack_start - PAGE_SIZE);
    p->pid = 0;
    curr_num_proc--;
}