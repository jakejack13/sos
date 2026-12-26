#include "stdlib/stdio.h"

#include "config.h"
#include "io/io.h"
#include "stdlib/stdstr.h"

/** The currently used standard iostream */
static struct iostream *iostream;

void stdio_init() {
    #ifdef USER
    iostream = glibc_iostream();
    #elif defined(PROGRAM)
    iostream = syscall_iostream();
    #elif CONFIG_UART_IO
    iostream = uart_iostream();
    #else
    #error "No standard io device selected in config.h"
    #endif
    (iostream->init)();
}

void prints(const char *s) {
    (iostream->prints)(s);
}

void printc(char c) {
    (iostream->printc)(c);
}

void printn(unsigned long n, unsigned int base) {
    char digits[8 * sizeof(n) + 1]; // enough for base 2
    size_t i = sizeof(digits) - 1;
    digits[i] = '\0';
    do {
        digits[--i] = "0123456789abcdef"[n % base];
        n /= base;
    } while (n != 0);
    prints(&digits[i]);
}

bool gets(char *buffer, size_t length) {
    return (iostream->gets)(buffer, length);
}

char getc() {
    return (iostream->getc)();
}
