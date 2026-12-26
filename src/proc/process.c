#include "proc/process.h"

#include "apps/apps.h"
#include "stdlib/stdstr.h"

#ifdef USER
#define PROGRAM(id) { .name = #id, .main = id##_main }
#else
#define PROGRAM(id) { .name = #id, .image = &id##_image }

// From images.S
extern const struct program_image helloworld_image, echo_image, crash_image, memtest_image, spin_image, uptime_image;
#endif

/** The programs available on the system */
static struct program programs[] = {
    PROGRAM(helloworld),
    PROGRAM(echo),
#ifndef USER
    // As a normal program, the host would end all of sos
    PROGRAM(crash),
    // These need the kernel's timer
    PROGRAM(memtest),
    PROGRAM(spin),
    PROGRAM(uptime),
#endif
};

#define NUM_PROGRAMS (sizeof(programs) / sizeof(programs[0]))

struct program *program_get(size_t index) {
    return index < NUM_PROGRAMS ? &programs[index] : NULL;
}

struct program *program_search(const char *name, size_t length) {
    for (size_t i = 0; i < NUM_PROGRAMS; i++) {
        struct program *p = &programs[i];
        if (strlen(p->name) == length && memcmp(p->name, name, length) == 0) return p;
    }
    return NULL;
}
