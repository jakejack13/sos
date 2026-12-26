/** Definitions of processes and programs */

#ifndef _PROCESS_H_
#define _PROCESS_H_

#include "stdlib/stdtypes.h"
#include "alloc/heapalloc.h"
#include "alloc/vm.h"
#include "program/image.h"

typedef unsigned int pid_t;

/** Definition of a program */
struct program {
    /** The name of the program */
    const char *name;
#ifdef USER
    /** The entrypoint into the program, which is a part of sos */
    int (*main)(int argc, char **argv);
#else
    /** The program's code and data, built separately from the kernel */
    const struct program_image *image;
#endif
};

/** Definition of a process, which is an instance of a program with a stack and heap */
struct process {
    /** The ID of the process */
    pid_t pid;
    /** The program that spawned this process */
    struct program *program;
    /** The number of command line arguments into the program */
    int argc;
    /** The command line arguments into the program, at an address that the program can use */
    char **argv;
    /** The start of the stack for this process. On the Raspberry Pi, this is the one that the kernel uses while
     * it does something for the process, and the program has its own */
    void *stack_start;
    /** The size of the stack for this process */
    size_t stack_size;
    /** The stack pointer */
    void *sp;
    /** The heap for this process. On the Raspberry Pi, the program has its own instead */
    struct heap_state heap;
#ifndef USER
    /** The address space of the program, or NULL for the kernel's own process */
    vm_space space;
    /** Where the program's stack starts, below its arguments */
    unsigned long program_sp;
    /** The address of the next page to add to the program's heap */
    unsigned long program_heap_end;
#endif
    /** The pid of the process this process is waiting for, if any*/
    pid_t waiting;
    /** The exit code of this process, once it has terminated */
    int exit_code;
    /** Whether this process is freed once it terminates, instead of when another process waits for it */
    bool detached;
    /** Whether this process has been interrupted and must end the next time it runs */
    bool interrupted;
};

/** Searches for and returns the program with the given name, or NULL if there is none */
struct program *program_search(const char *name, size_t length);

/** Returns the program at the given position in the list of available programs, or NULL if past the end */
struct program *program_get(size_t index);

#endif //_PROCESS_H_