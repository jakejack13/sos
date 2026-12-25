#include "proc/process.h"

#include "apps/apps.h"
#include "stdlib/stdstr.h"

/** The programs available on the system */
static struct program programs[] = {
    { .name = "helloworld", .main = helloworld_main },
    { .name = "echo", .main = echo_main },
#ifndef USER
    // As a normal program, the host would end all of sos
    { .name = "crash", .main = crash_main },
    // These need the kernel's timer
    { .name = "spin", .main = spin_main },
    { .name = "uptime", .main = uptime_main },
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
