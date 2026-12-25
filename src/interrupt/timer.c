#include "interrupt/timer.h"

#ifndef USER

#include "interrupt/interrupt.h"
#include "proc/scheduler.h"

/** The interrupt of the timer that is built into each core */
#define TIMER_INTERRUPT 30

/** The number of ticks since the timer was started */
static volatile unsigned long ticks;
/** How much the processor's counter goes up between ticks */
static unsigned long interval;
/** The value of the processor's counter at the next tick */
static unsigned long next_tick;

/** Sets the timer to interrupt at the next tick, which also ends the current interrupt */
static void schedule_tick() {
    // Counting from the last tick instead of from now stops small delays from adding up
    next_tick += interval;
    __asm__ volatile("msr cntp_cval_el0, %0\n isb" :: "r"(next_tick));
}

static void handle_tick() {
    ticks++;
    schedule_tick();
    scheduler_tick();
}

void timer_init() {
    unsigned long frequency;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(frequency));
    interval = frequency / TICKS_PER_SECOND;
    ticks = 0;
    __asm__ volatile("isb\n mrs %0, cntpct_el0" : "=r"(next_tick));
    schedule_tick();
    __asm__ volatile("msr cntp_ctl_el0, %0" :: "r"(1ul)); // on
    interrupt_register(TIMER_INTERRUPT, handle_tick);
}

unsigned long timer_ticks() {
    return ticks;
}

#endif
