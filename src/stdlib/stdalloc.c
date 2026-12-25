#include "stdlib/stdalloc.h"

#include "alloc/heapalloc.h"
#include "alloc/pagealloc.h"
#include "stdlib/stdstr.h"

struct heap_state *current_heap;

void stdalloc_init() {
    page_init();
}

void *malloc(size_t size) {
    return heap_malloc(current_heap, size);
}

void *calloc(size_t n, size_t size) {
    if (size != 0 && n > (size_t) -1 / size) return NULL; // n * size would overflow
    void *p = malloc(n * size);
    if (p != NULL) memset(p, 0, n * size);
    return p;
}

void *realloc(void *p, size_t size) {
    return heap_realloc(current_heap, p, size);
}

bool free(void *p) {
    return heap_free(current_heap, p);
}
