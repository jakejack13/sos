#ifndef USER

#include "apps/apps.h"

#include "interrupt/timer.h"
#include "stdlib/stdalloc.h"
#include "stdlib/stdio.h"

/** How long to check for, so that other processes get many turns */
#define DURATION (3 * TICKS_PER_SECOND)

#define NUM_CHUNKS 64
#define CHUNK_SIZE 1000

/** These are at the same addresses in every process that runs this program */
static unsigned long initialized = 1;
static unsigned long zeroed;
static unsigned char *chunks[NUM_CHUNKS];

/** Returns whether all of this program's memory still holds the seed */
static bool intact(unsigned long seed) {
    if (initialized != seed || zeroed != seed) return false;
    for (int i = 0; i < NUM_CHUNKS; i++) {
        for (int j = 0; j < CHUNK_SIZE; j++) {
            if (chunks[i][j] != (unsigned char) (seed + i)) return false;
        }
    }
    return true;
}

int memtest_main(int argc, char **argv) {
    unsigned long start = timer_ticks();
    bool ok = initialized == 1 && zeroed == 0; // not what an earlier process left behind
    // Processes that run at the same time have different arguments, or else start at different times
    unsigned long seed = start + (argc > 1 ? argv[1][0] : 0) + 2;
    initialized = seed;
    zeroed = seed;
    for (int i = 0; i < NUM_CHUNKS; i++) {
        chunks[i] = malloc(CHUNK_SIZE);
        if (chunks[i] == NULL) {
            prints("Out of memory\n");
            return -1;
        }
        for (int j = 0; j < CHUNK_SIZE; j++) chunks[i][j] = seed + i;
    }
    while (ok && timer_ticks() - start < DURATION) ok = intact(seed);
    prints(ok ? "Memory intact\n" : "Memory was changed by something else\n");
    return ok ? EXIT_SUCCESS : -1;
}

#endif
