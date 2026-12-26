#include "config.h"

#include "alloc/vm.h"
#include "stdlib/stdio.h"
#include "stdlib/stdstr.h"
#include "interrupt/exception.h"
#include "interrupt/interrupt.h"
#include "interrupt/timer.h"
#include "io/framebuffer.h"
#include "proc/scheduler.h"
#include "stdlib/stdalloc.h"
#include "proc/shell.h"

/** Initializes all necessary modules */
void init() {
    stdalloc_init();
    interrupt_init();
    stdio_init();
    scheduler_init();
#ifndef USER
    exception_init();
    vm_init();
    timer_init();
    interrupt_enable();
#endif
}

int main() {
    init();
#if SHELL
    shell_main();
#elif HELLO_WORLD
    fb_init();
    fb_paint_screen(BLACK);
    fb_draw_string(100,100,"Hello, world!", default_font);
#else
    prints("Hello, world!\n");
    while (1) {
        printc(getc());
    }
#endif
    return 0;
}
