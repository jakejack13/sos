/** The interrupt manager, which runs a handler when a device asks for attention */

#ifndef _INTERRUPT_H_
#define _INTERRUPT_H_

#include "stdlib/stdtypes.h"

/** The number of interrupts that the interrupt controller supports */
#define NUM_INTERRUPTS 256

/** Initializes the interrupt controller. No interrupts arrive until they are enabled */
void interrupt_init();

/** Lets the interrupt with the given id arrive and runs the handler each time it does.
 * Handlers run with interrupts disabled, on the stack of whichever process was interrupted */
void interrupt_register(unsigned int id, void (*handler)());

/** Runs the handler of the interrupt that arrived, then switches to another process if that is due.
 * Called with interrupts disabled */
void interrupt_handle();

/** Enables interrupts on this core */
void interrupt_enable();

/** Disables interrupts on this core, so that no other process can run until they are restored.
 * Returns whether they were enabled, to pass to interrupt_restore */
bool interrupt_disable();

/** Enables interrupts again if they were enabled before the matching call to interrupt_disable */
void interrupt_restore(bool enabled);

/** Sleeps until an interrupt arrives. If interrupts are disabled, its handler runs once they are enabled */
void interrupt_wait();

#endif //_INTERRUPT_H_
