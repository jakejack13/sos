#ifndef USER

#include "apps/apps.h"

#include "interrupt/timer.h"
#include "stdlib/stdio.h"

int uptime_main(int argc, char **argv) {
    unsigned long ticks = timer_ticks();
    unsigned long hundredths = ticks % TICKS_PER_SECOND * 100 / TICKS_PER_SECOND;
    prints("Up ");
    printn(ticks / TICKS_PER_SECOND, 10);
    prints(hundredths < 10 ? ".0" : ".");
    printn(hundredths, 10);
    prints(" seconds\n");
    return EXIT_SUCCESS;
}

#endif
