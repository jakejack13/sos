/**
 * Universal Asynchronous Receiver/Transmitter
 */

#ifndef _UART_H_
#define _UART_H_

#include "stdlib/stdtypes.h"

/** Initializes the UART subsystem */
void uart_init();
/** Transmits a byte over UART */
void uart_writebyte(char c);
/** Transmits a null terminated string over UART */
void uart_writestring(const char *buffer);
/** Receives a byte over UART */
char uart_readbyte();
/** Receives a line over UART into a null terminated string, dropping what does not fit in the given size.
 * Prints what is typed back to the sender and handles backspace. Always returns true, since UART never ends */
bool uart_readstring(char *buffer, size_t size);

#endif //_UART_H_
