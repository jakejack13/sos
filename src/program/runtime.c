/** The part of a program that runs around its main function, and that asks the kernel for what the standard
 * library needs. Every program gets its own copy of this and of the standard library */

#include "alloc/heapalloc.h"
#include "alloc/pagealloc.h"
#include "interrupt/timer.h"
#include "io/io.h"
#include "program/syscall.h"
#include "stdlib/stdio.h"
#include "stdlib/stdstr.h"

/** The entrypoint of the program. The Makefile makes this the one from include/apps/apps.h */
int program_main(int argc, char **argv);

static struct heap_state heap;

static unsigned long syscall(enum syscall_number number, unsigned long a, unsigned long b) {
    register unsigned long x8 __asm__("x8") = number;
    register unsigned long x0 __asm__("x0") = a;
    register unsigned long x1 __asm__("x1") = b;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory");
    return x0;
}

/** The first function to run in every program */
void program_start(int argc, char **argv) {
    current_heap = &heap; // empty until the program allocates something
    stdio_init();
    syscall(SYSCALL_EXIT, program_main(argc, argv), 0);
}

void *page_alloc() {
    return (void *) syscall(SYSCALL_ADD_PAGE, 0, 0);
}

bool page_free(void *p) {
    return false; // the kernel frees all of the program's pages when it ends
}

void page_init() {}

unsigned long timer_ticks() {
    return syscall(SYSCALL_TICKS, 0, 0);
}

static void init() {}

static void print(const char *s) {
    syscall(SYSCALL_PRINT, (unsigned long) s, strlen(s));
}

static void print_char(char c) {
    syscall(SYSCALL_PRINT_CHAR, c, 0);
}

static bool get_line(char *buffer, size_t length) {
    return syscall(SYSCALL_GET_LINE, (unsigned long) buffer, length) != 0;
}

static char get_char() {
    return syscall(SYSCALL_GET_CHAR, 0, 0);
}

struct iostream *syscall_iostream() {
    static struct iostream io;
    io.init = init;
    io.prints = print;
    io.printc = print_char;
    io.gets = get_line;
    io.getc = get_char;
    return &io;
}
