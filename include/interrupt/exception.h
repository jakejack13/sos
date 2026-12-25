/** Handling of exceptions, which the processor raises when it cannot carry on with the running code */

#ifndef _EXCEPTION_H_
#define _EXCEPTION_H_

/** Starts catching exceptions. Until then, a crash hangs the system without a message */
void exception_init();

#endif //_EXCEPTION_H_
