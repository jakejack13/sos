/** Virtual memory, which decides what the kernel and each program can access.
 *
 * Every address space has the same layout, in which only the programs part differs between processes:
 *   0x00000000  the kernel and all pages, at their physical addresses. Programs cannot access them
 *   0x80000000  the program: its stack, then its image, then its heap
 *   0xFC000000  the devices, which programs cannot access either
 */

#ifndef _VM_H_
#define _VM_H_

#include "stdlib/stdtypes.h"

/** The part of an address space that belongs to the program */
#define PROGRAM_SPACE_START 0x80000000ul
#define PROGRAM_SPACE_END   0xC0000000ul

/** The stack of a program grows down from here. What is below it stays unmapped, so an overflow is caught */
#define PROGRAM_STACK_END   0x80010000ul
#define PROGRAM_STACK_SIZE  (16 * 1024)

/** The heap of a program, up to the size that it can have */
#define PROGRAM_HEAP_START  0x90000000ul
#define PROGRAM_HEAP_END    0x94000000ul

/** The top level page table of an address space */
typedef unsigned long *vm_space;

/** Turns on virtual memory in the kernel's own address space. The pager must have been initialized */
void vm_init();

/** Lets the kernel access the memory in the given range, at its physical address.
 * Returns false if out of memory */
bool vm_map_kernel(unsigned long start, unsigned long size);

/** Creates an address space without any memory for the program. Returns NULL if out of memory */
vm_space vm_create();

/** Frees the address space and the pages that were added to it. It must not be in use */
void vm_free(vm_space space);

/** Starts using the address space, or that of the kernel if it is NULL */
void vm_switch(vm_space space);

/** Adds a new zeroed page at the address, which the program can read and write.
 * Returns where the kernel can access it, or NULL if out of memory */
void *vm_add_page(vm_space space, unsigned long address);

/** Lets the program read a page that belongs to the kernel at the address, and also run the code in it if
 * executable is true. Returns false if out of memory */
bool vm_share_page(vm_space space, unsigned long address, const void *page, bool executable);

/** Returns whether the current program itself could read, or write, all of the given memory.
 * The kernel must check this before it uses an address that a program gave it */
bool vm_program_can_access(unsigned long address, size_t size, bool write);

#endif //_VM_H_
