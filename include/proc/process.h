/** Definitions of processes and programs */

#ifndef _PROCESS_H_
#define _PROCESS_H_

#include "stdlib/stdtypes.h"
#include "alloc/heapalloc.h"

typedef unsigned int pid_t;

/** Definition of a program, which are the text and data sections of an executable */
struct program {
    /** The name of the program */
    const char *name;
    /** The entrypoint into the program */
    int (*main)(int argc, char **argv);
    /** The start of the data section */
    void *data;
    /** The size of the data section */
    size_t data_size;
};

/** Definition of a process, which is an instance of a program with a stack and heap */
struct process {
    /** The ID of the process */
    pid_t pid;
    /** The program that spawned this process */
    struct program *program;
    /** The number of command line arguments into the program */
    int argc;
    /** The command line arguments into the program */
    char **argv;
    /** The start of the stack for this process */
    void *stack_start;
    /** The size of the stack for this process */
    size_t stack_size;
    /** The stack pointer */
    void *sp;
    /** The heap for this process */
    struct heap_state heap;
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