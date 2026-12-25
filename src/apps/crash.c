#include "apps/apps.h"

int crash_main(int argc, char **argv) {
    unsigned long misaligned = 1;
    return *(volatile int *) misaligned;
}
