#include "alloc/heapalloc.h"

#include "alloc/pagealloc.h"
#include "stdlib/stdstr.h"

/** The alignment of every chunk */
#define ALIGNMENT 16

/** The header in front of every chunk of memory. The chunks of a page are contiguous */
struct chunk {
    /** The next chunk in the same page, or NULL if this is the last one */
    struct chunk *next;
    /** The size of the chunk, excluding this header */
    size_t size;
    /** True if the chunk is currently allocated */
    bool used;
} __attribute__((aligned(ALIGNMENT)));

/** The header at the start of every page of a heap */
struct heap_page {
    /** The next page in the same heap */
    struct heap_page *next;
} __attribute__((aligned(ALIGNMENT)));

/** The size of the largest chunk that fits in a page */
#define MAX_CHUNK_SIZE (PAGE_SIZE - sizeof(struct heap_page) - sizeof(struct chunk))

/** Returns the first chunk of the page */
static struct chunk *first_chunk(struct heap_page *page) {
    return (struct chunk *) (page + 1);
}

/** Adds a new page to the heap. Returns NULL if there are no pages left */
static struct heap_page *grow(struct heap_state *state) {
    struct heap_page *page = page_alloc();
    if (page == NULL) return NULL;

    struct chunk *chunk = first_chunk(page);
    chunk->next = NULL;
    chunk->size = MAX_CHUNK_SIZE;
    chunk->used = false;

    page->next = state->page;
    state->page = page;
    state->size += PAGE_SIZE;
    return page;
}

/** Finds an unused chunk in the page of at least the given size */
static struct chunk *find_space(struct heap_page *page, size_t size) {
    for (struct chunk *c = first_chunk(page); c != NULL; c = c->next) {
        if (!c->used && c->size >= size) return c;
    }
    return NULL;
}

/** Finds the allocated chunk that p points to and stores the page that contains it */
static struct chunk *find_chunk(struct heap_state *state, void *p, struct heap_page **page) {
    for (*page = state->page; *page != NULL; *page = (*page)->next) {
        for (struct chunk *c = first_chunk(*page); c != NULL; c = c->next) {
            if (c + 1 == p) return c->used ? c : NULL;
        }
    }
    return NULL;
}

void heap_init(struct heap_state *state) {
    state->page = NULL;
    state->size = 0;
    grow(state);
}

void heap_done(struct heap_state *state) {
    struct heap_page *page = state->page;
    while (page != NULL) {
        struct heap_page *next = page->next;
        page_free(page);
        page = next;
    }
    state->page = NULL;
    state->size = 0;
}

void *heap_malloc(struct heap_state *state, size_t size) {
    if (size == 0 || size > MAX_CHUNK_SIZE) return NULL;
    size = (size + ALIGNMENT - 1) / ALIGNMENT * ALIGNMENT;

    struct chunk *chunk = NULL;
    for (struct heap_page *page = state->page; page != NULL && chunk == NULL; page = page->next) {
        chunk = find_space(page, size);
    }
    if (chunk == NULL) {
        struct heap_page *page = grow(state);
        if (page == NULL) return NULL;
        chunk = first_chunk(page);
    }

    // Split off the rest of the chunk if it is large enough to be useful
    if (chunk->size - size >= sizeof(struct chunk) + ALIGNMENT) {
        struct chunk *rest = (struct chunk *) ((char *) (chunk + 1) + size);
        rest->next = chunk->next;
        rest->size = chunk->size - size - sizeof(struct chunk);
        rest->used = false;
        chunk->next = rest;
        chunk->size = size;
    }
    chunk->used = true;
    return chunk + 1;
}

void *heap_realloc(struct heap_state *state, void *p, size_t size) {
    if (p == NULL) return heap_malloc(state, size);

    struct heap_page *page;
    struct chunk *chunk = find_chunk(state, p, &page);
    if (chunk == NULL) return NULL;
    if (size != 0 && size <= chunk->size) return p;

    void *resized = heap_malloc(state, size);
    if (resized == NULL) return NULL;
    memcpy(resized, p, chunk->size);
    heap_free(state, p);
    return resized;
}

bool heap_free(struct heap_state *state, void *p) {
    struct heap_page *page;
    struct chunk *chunk = find_chunk(state, p, &page);
    if (chunk == NULL) return false;
    chunk->used = false;

    // Merge neighbouring unused chunks
    struct chunk *c = first_chunk(page);
    while (c->next != NULL) {
        if (!c->used && !c->next->used) {
            c->size += sizeof(struct chunk) + c->next->size;
            c->next = c->next->next;
        } else {
            c = c->next;
        }
    }
    return true;
}
