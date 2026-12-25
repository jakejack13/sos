/** A timer that interrupts the processor at a regular interval */

#ifndef _TIMER_H_
#define _TIMER_H_

/** How often the timer ticks */
#define TICKS_PER_SECOND 100

/** Starts the timer. The interrupt manager must have been initialized */
void timer_init();

/** Returns the number of ticks since the timer was started */
unsigned long timer_ticks();

#endif //_TIMER_H_
