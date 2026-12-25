/** Dynamic memory allocator that allocates memory from various heap pages */

#ifndef _HEAPALLOC_H_
#define _HEAPALLOC_H_

#include "stdlib/stdtypes.h"

/** The heap for the process currently executing */
extern struct heap_state *current_heap;

/** The state of a heap, which grows one page at a time */
struct heap_state {
    /** The most recently added page, which links to the others */
    void *page;
    /** The total size of all pages in the heap */
    size_t size;
};

/** Asks the kernel for a page for allocation and initializes the allocator */
void heap_init(struct heap_state *state);

/** Frees all pages used for allocation */
void heap_done(struct heap_state *state);

/** Allocates a chunk of memory of the given size on the heap. Returns NULL if
 * out of memory or if the chunk cannot fit within a single page */
void *heap_malloc(struct heap_state *state, size_t size);

/** Resizes a chunk of memory previously allocated by malloc. Returns NULL and
 * leaves the chunk untouched on failure */
void *heap_realloc(struct heap_state *state, void *p, size_t size);

/** Frees a chunk of memory previously allocated by malloc. Returns false if p
 * is not an allocated chunk of this heap */
bool heap_free(struct heap_state *state, void *p);

#endif //_HEAPALLOC_H_