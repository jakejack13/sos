/** The kernel's side of system calls */

#ifndef _INTERRUPT_SYSCALL_H_
#define _INTERRUPT_SYSCALL_H_

#include "interrupt/exception.h"
#include "stdlib/stdtypes.h"

/** Carries out the system call that the current program made and stores its result in the frame.
 * Returns false if the program gave an address that it cannot use itself, which is then stored in the frame */
bool syscall_handle(struct exception_frame *frame);

#endif //_INTERRUPT_SYSCALL_H_
