#ifndef USER

#include "apps/apps.h"

#include "program/syscall.h"
#include "stdlib/stdio.h"
#include "stdlib/stdstr.h"

/** An address in the code of the kernel */
#define KERNEL_ADDRESS 0x80000ul
/** The address of the serial port */
#define DEVICE_ADDRESS 0xFE215040ul

static void crash_null() {
    // Not exactly NULL, since compilers may drop code that uses that
    *(volatile char *) 1ul;
}

static void crash_kernel() {
    *(volatile int *) KERNEL_ADDRESS = 0;
}

static void crash_peek() {
    *(volatile int *) KERNEL_ADDRESS;
}

static void crash_device() {
    *(volatile int *) DEVICE_ADDRESS = 'x';
}

static void crash_jump() {
    ((void (*)()) KERNEL_ADDRESS)();
}

static void crash_code() {
    *(volatile int *) crash_code = 0;
}

static void crash_data() {
    static unsigned int instruction = 0xD65F03C0; // ret
    ((void (*)()) &instruction)();
}

/** Calls itself until the stack is full */
static int crash_stack() {
    volatile char used[256];
    used[0] = 1;
    return used[0] ? crash_stack() + used[0] : 0;
}

static void crash_interrupts() {
    __asm__ volatile("msr daifset, #2");
}

/** Makes a system call with an address and size */
static void syscall(unsigned long number, unsigned long address, unsigned long size) {
    register unsigned long x8 __asm__("x8") = number;
    register unsigned long x0 __asm__("x0") = address;
    register unsigned long x1 __asm__("x1") = size;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory");
}

static void crash_print() {
    syscall(SYSCALL_PRINT, KERNEL_ADDRESS, 16);
}

static void crash_input() {
    syscall(SYSCALL_GET_LINE, (unsigned long) crash_input, 16);
}

/** The ways to crash */
static const struct {
    const char *name;
    void (*crash)();
    const char *description;
} ways[] = {
    { "null", crash_null, "read from a null pointer" },
    { "kernel", crash_kernel, "write to the kernel" },
    { "peek", crash_peek, "read from the kernel" },
    { "device", crash_device, "write to the serial port" },
    { "jump", crash_jump, "run the kernel's code" },
    { "code", crash_code, "write to its own code" },
    { "data", crash_data, "run its own data" },
    { "stack", (void (*)()) crash_stack, "use too much stack" },
    { "interrupts", crash_interrupts, "turn off interrupts" },
    { "print", crash_print, "make the kernel print its own memory" },
    { "input", crash_input, "make the kernel write input to code" },
};

#define NUM_WAYS (sizeof(ways) / sizeof(ways[0]))

int crash_main(int argc, char **argv) {
    const char *name = argc > 1 ? argv[1] : ways[0].name;
    size_t length = strlen(name);
    for (size_t i = 0; i < NUM_WAYS; i++) {
        if (strlen(ways[i].name) != length || memcmp(ways[i].name, name, length) != 0) continue;
        ways[i].crash();
        prints("Nothing stopped this program\n");
        return -1;
    }
    prints("Ways to crash:\n");
    for (size_t i = 0; i < NUM_WAYS; i++) {
        prints("  ");
        prints(ways[i].name);
        prints(": ");
        prints(ways[i].description);
        prints("\n");
    }
    return -1;
}

#endif
