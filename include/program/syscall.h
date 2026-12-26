/** System calls, which are how a program asks the kernel to do something that it cannot do itself.
 * The number of the call goes in x8, its arguments in x0 and x1, and the result comes back in x0 */

#ifndef _SYSCALL_H_
#define _SYSCALL_H_

enum syscall_number {
    /** Ends the program with the exit code x0 */
    SYSCALL_EXIT,
    /** Prints the x1 characters at x0 */
    SYSCALL_PRINT,
    /** Prints the character x0 */
    SYSCALL_PRINT_CHAR,
    /** Gets a line of input into the x1 characters at x0. Returns 0 if the input has ended */
    SYSCALL_GET_LINE,
    /** Returns a character of input */
    SYSCALL_GET_CHAR,
    /** Adds a zeroed page to the program's memory. Returns its address, or 0 if there are none left */
    SYSCALL_ADD_PAGE,
    /** Returns the number of timer ticks since sos started */
    SYSCALL_TICKS,
};

#endif //_SYSCALL_H_
