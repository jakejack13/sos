/** 
 * Interface to io streams
 */

#ifndef _IO_H_
#define _IO_H_

#include "stdlib/stdtypes.h"

/** The data structure used to print to in and get from out */
struct iostream {
    /** The state of the io stream */
    void *state;
    /** Initializes the io stream */
    void (*init)(void);
    /** Prints the string to out */
    void (*prints)(const char *s);
    /** Prints the character to out */
    void (*printc)(char c);
    /** Gets a line from in without its newline, dropping what does not fit in the given length.
     * Returns false if in has ended */
    bool (*gets)(char *buffer, size_t length);
    /** Gets a character from in */
    char (*getc)(void);
};

/** Returns a UART io stream */
struct iostream *uart_iostream();

/** Returns an io stream for programs, which asks the kernel to do the work */
struct iostream *syscall_iostream();

/** Returns a glibc io stream */
struct iostream *glibc_iostream();

#endif //_IO_H_