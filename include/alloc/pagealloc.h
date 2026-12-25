/** Memory allocation part of the pager that allocates pages from a defined space in memory */

#ifndef _PAGEALLOC_H_
#define _PAGEALLOC_H_

#include "stdlib/stdtypes.h"

/** The size of pages in the system. Process stacks are one page, and the host's
 * libc needs far more stack than sos does, so pages are larger in userspace mode */
#ifdef USER
#define PAGE_SIZE (64 * 1024)
#else
#define PAGE_SIZE (4 * 1024)
#endif

/** Initializes the paging system */
void page_init();

/** Allocates a zeroed page of memory. Returns NULL if there are none left */
void *page_alloc();

/** Frees a previously allocated page. Returns false if p is not a page */
bool page_free(void *p);

#endif //_PAGEALLOC_H_