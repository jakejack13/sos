/** Scheduler for all processes spawned by the operating system and user */

#ifndef _SCHEDULER_H_
#define _SCHEDULER_H_

#include "proc/process.h"

/** Initializes the scheduler */
void scheduler_init();

/** Spawns a process that is an instance of the given program and returns the pid of the process,
 * or 0 if it could not be created */
pid_t scheduler_spawn(struct program *p, int argc, char **argv);

/** Waits for the process with the given pid to finish running and returns the exit code of the process,
 * or -1 if there is no such process */
unsigned int scheduler_wait(pid_t pid);

/** Lets the process with the given pid finish on its own. It can no longer be waited for */
void scheduler_detach(pid_t pid);

/** Called by the timer. Makes a switch to another process due */
void scheduler_tick();

/** Switches to the next process if a switch is due and another process can run. Interrupts must be disabled */
void scheduler_switch_if_due();

/** Ends the current process with the given exit code. Never returns */
void scheduler_exit(int code);

/** Returns the process that is currently running. The kernel's own process has pid 0 */
struct process *scheduler_current();

#endif //_SCHEDULER_H_