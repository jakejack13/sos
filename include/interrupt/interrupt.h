/** The interrupt manager, which runs a handler when a device asks for attention */

#ifndef _INTERRUPT_H_
#define _INTERRUPT_H_

/** The number of interrupts that are private to a processor core. Others are not supported yet */
#define NUM_INTERRUPTS 32

/** Initializes the interrupt controller. No interrupts arrive until they are enabled */
void interrupt_init();

/** Lets the interrupt with the given id arrive and runs the handler each time it does.
 * Handlers run with interrupts disabled, on the stack of whichever process was interrupted */
void interrupt_register(unsigned int id, void (*handler)());

/** Enables interrupts on this core */
void interrupt_enable();

#endif //_INTERRUPT_H_
