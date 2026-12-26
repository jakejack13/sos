#include "alloc/pagealloc.h"

#include "config.h"
#include "interrupt/interrupt.h"
#include "stdlib/stdstr.h"

#ifdef USER
/** Stands in for the pages section of the linker script */
static char user_pagespace[USER_PAGESPACE_SIZE] __attribute__((aligned(PAGE_SIZE)));
#else
extern char __pagespace_start; // linker symbol
extern char __pagespace_size; // linker symbol
#endif

/** A page that has been freed */
struct free_page {
    /** The next free page */
    struct free_page *next;
};

/** The pointer to the start of the page space, the pages section of memory where all pages are allocated from */
static char *pagespace;
/** The length of the page space */
static unsigned long ps_size;
/** The length of the part of the page space that has been handed out at least once */
static unsigned long ps_used;
/** The pages that have been freed and can be reused */
static struct free_page *free_pages;

void page_init() {
    #ifdef USER
    pagespace = user_pagespace;
    ps_size = USER_PAGESPACE_SIZE;
    #else
    pagespace = &__pagespace_start;
    ps_size = (unsigned long) &__pagespace_size;
    #endif
    ps_used = 0;
    free_pages = NULL;
}

void *page_alloc() {
    void *page = NULL;
    bool enabled = interrupt_disable();
    if (free_pages != NULL) {
        page = free_pages;
        free_pages = free_pages->next;
    } else if (ps_used + PAGE_SIZE <= ps_size) {
        page = pagespace + ps_used;
        ps_used += PAGE_SIZE;
    }
    interrupt_restore(enabled);
    if (page != NULL) memset(page, 0, PAGE_SIZE);
    return page;
}

bool page_free(void *p) {
    char *page = p;
    if (page < pagespace || page >= pagespace + ps_used) return false;
    if ((page - pagespace) % PAGE_SIZE != 0) return false;

    struct free_page *freed = p;
    bool enabled = interrupt_disable();
    freed->next = free_pages;
    free_pages = freed;
    interrupt_restore(enabled);
    return true;
}
