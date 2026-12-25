#include "stdlib/stdhash.h"

unsigned int fnv_1a(const void *data, size_t n) {
    const unsigned char *bytes = data;
    unsigned int hash = 0x811C9DC5;
    for (size_t i = 0; i < n; i++) {
        hash ^= bytes[i];
        hash *= 0x01000193;
    }
    return hash;
}
