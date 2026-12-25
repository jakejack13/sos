#include "alloc/heapalloc.h"

#include "alloc/pagealloc.h"
#include "stdlib/stdstr.h"

/** The number of bytes that each metadata node keeps track of. Every chunk is aligned to this */
#define UNIT_SIZE 16

/** Represents a node of metadata that maps to the corresponding unit in the heap page's pool */
struct node {
    /** The number of units allocated for the chunk. Only used by head nodes, 0 for all others */
    unsigned short allocated : 14;
    /** Determines whether the unit is currently allocated or not */
    unsigned short used : 1;
    /** Determines whether the unit is the first of a chunk of allocated memory */
    unsigned short head : 1;
};

/** The size of the header at the start of a heap page, excluding the metadata */
#define HEADER_SIZE 16

/** The number of units in the pool of a heap page */
#define NUM_UNITS ((PAGE_SIZE - HEADER_SIZE) / (UNIT_SIZE + sizeof(struct node)))

/** A page of a heap. The metadata is kept apart from the pool of memory that is handed out */
struct heap_page {
    /** The next page in the same heap */
    struct heap_page *next;
    /** The metadata nodes that map to the units of the pool */
    struct node metadata[NUM_UNITS] __attribute__((aligned(HEADER_SIZE)));
    /** The memory that is handed out by the allocator */
    char pool[NUM_UNITS][UNIT_SIZE] __attribute__((aligned(UNIT_SIZE)));
};

_Static_assert(sizeof(struct heap_page) <= PAGE_SIZE, "a heap page must fit in a page");
_Static_assert(NUM_UNITS < (1 << 14), "a chunk's size must fit in its node");

/** Returns the number of units needed to hold the given number of bytes */
static size_t to_units(size_t size) {
    return size / UNIT_SIZE + (size % UNIT_SIZE != 0);
}

/** Adds a new page to the heap. Returns NULL if there are no pages left */
static struct heap_page *grow(struct heap_state *state) {
    struct heap_page *page = page_alloc(); // zeroed, so every unit starts out unused
    if (page == NULL) return NULL;
    page->next = state->page;
    state->page = page;
    state->size += PAGE_SIZE;
    return page;
}

/** Finds the head node of the chunk that p points to and stores the page that contains it.
 * Returns NULL if p is not an allocated chunk of this heap */
static struct node *find_element(struct heap_state *state, void *p, struct heap_page **page) {
    char *element = p;
    for (*page = state->page; *page != NULL; *page = (*page)->next) {
        char *pool = (*page)->pool[0];
        if (element < pool || element >= pool + sizeof((*page)->pool)) continue;
        if ((element - pool) % UNIT_SIZE != 0) return NULL;
        struct node *node = &(*page)->metadata[(element - pool) / UNIT_SIZE];
        return node->head ? node : NULL;
    }
    return NULL;
}

/** Finds a run of unused units in the page. Returns the first node of the run */
static struct node *find_space(struct heap_page *page, size_t units) {
    size_t start = 0;
    size_t i = 0;
    while (i < NUM_UNITS) {
        struct node *node = &page->metadata[i];
        if (node->used) {
            // Always the head of a chunk, since chunks are skipped as a whole
            i += node->allocated;
            start = i;
        } else {
            i++;
            if (i - start == units) return &page->metadata[start];
        }
    }
    return NULL;
}

/** Marks the units as a chunk of allocated memory */
static void mark_used(struct node *head, size_t units) {
    for (size_t i = 0; i < units; i++) head[i].used = 1;
    head->head = 1;
    head->allocated = units;
}

/** Marks the units as unused */
static void mark_unused(struct node *nodes, size_t units) {
    for (size_t i = 0; i < units; i++) {
        nodes[i].used = 0;
        nodes[i].head = 0;
        nodes[i].allocated = 0;
    }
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
    size_t units = to_units(size);
    if (units == 0 || units > NUM_UNITS) return NULL;

    struct heap_page *page = state->page;
    struct node *head = NULL;
    while (page != NULL) {
        head = find_space(page, units);
        if (head != NULL) break;
        page = page->next;
    }
    if (head == NULL) {
        page = grow(state);
        if (page == NULL) return NULL;
        head = page->metadata;
    }

    mark_used(head, units);
    return page->pool[head - page->metadata];
}

void *heap_realloc(struct heap_state *state, void *p, size_t size) {
    if (p == NULL) return heap_malloc(state, size);

    struct heap_page *page;
    struct node *head = find_element(state, p, &page);
    if (head == NULL) return NULL;

    size_t units = to_units(size);
    size_t old_units = head->allocated;
    if (units == 0) return NULL;
    if (units <= old_units) {
        mark_unused(head + units, old_units - units);
        head->allocated = units;
        return p;
    }

    void *resized = heap_malloc(state, size);
    if (resized == NULL) return NULL;
    memcpy(resized, p, old_units * UNIT_SIZE);
    mark_unused(head, old_units);
    return resized;
}

bool heap_free(struct heap_state *state, void *p) {
    struct heap_page *page;
    struct node *head = find_element(state, p, &page);
    if (head == NULL) return false;
    mark_unused(head, head->allocated);
    return true;
}
