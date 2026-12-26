#include "alloc/vm.h"

#ifndef USER

#include "alloc/pagealloc.h"
#include "interrupt/interrupt.h"
#include "stdlib/stdstr.h"

/** The size of the kernel's stack, which grows down from the kernel's code */
#define KERNEL_STACK_SIZE (64 * 1024)

/** The part of the address space with all devices, including the interrupt controller */
#define DEVICES_START 0xFC000000ul
#define DEVICES_SIZE  0x04000000ul

/** The number of entries in a page table */
#define NUM_ENTRIES 512

/** The amount of memory that an entry of each level of table covers. An address space has 4 GB, which takes
 * four entries of a level 1 table */
#define LEVEL1_SIZE (1ul << 30)
#define LEVEL2_SIZE (1ul << 21)
#define NUM_LEVEL1_ENTRIES 4

/** The fields of an entry in a page table */
enum entry_fields {
    ENTRY_VALID      = 1ul << 0,
    /** Set if the entry is for another table or a single page, and not for a block of pages */
    ENTRY_TABLE      = 1ul << 1,
    /** Selects the type of memory from MAIR */
    ENTRY_DEVICE     = 0ul << 2,
    ENTRY_NORMAL     = 1ul << 2,
    /** Programs can access the memory */
    ENTRY_PROGRAM    = 1ul << 6,
    ENTRY_READ_ONLY  = 1ul << 7,
    /** Without this, the first access raises an exception */
    ENTRY_ACCESSED   = 1ul << 10,
    /** The kernel cannot run code from the memory */
    ENTRY_KERNEL_NX  = 1ul << 53,
    /** Programs cannot run code from the memory */
    ENTRY_PROGRAM_NX = 1ul << 54,
    /** Ignored by the processor. Set if the page is freed along with the address space */
    ENTRY_OWNED      = 1ul << 55,
};

/** The bits of an entry that hold the address of the table, block or page */
#define ENTRY_ADDRESS 0x0000FFFFFFFFF000ul

#define KERNEL_CODE   (ENTRY_NORMAL | ENTRY_READ_ONLY | ENTRY_PROGRAM_NX)
#define KERNEL_CONST  (ENTRY_NORMAL | ENTRY_READ_ONLY | ENTRY_PROGRAM_NX | ENTRY_KERNEL_NX)
#define KERNEL_DATA   (ENTRY_NORMAL | ENTRY_PROGRAM_NX | ENTRY_KERNEL_NX)
#define KERNEL_DEVICE (ENTRY_DEVICE | ENTRY_PROGRAM_NX | ENTRY_KERNEL_NX)
#define PROGRAM_CODE  (ENTRY_NORMAL | ENTRY_PROGRAM | ENTRY_READ_ONLY | ENTRY_KERNEL_NX)
#define PROGRAM_CONST (PROGRAM_CODE | ENTRY_PROGRAM_NX)
#define PROGRAM_DATA  (ENTRY_NORMAL | ENTRY_PROGRAM | ENTRY_PROGRAM_NX | ENTRY_KERNEL_NX | ENTRY_OWNED)

/** Memory type 0 is for devices and type 1 is normal memory. Neither is cached */
#define MAIR_VALUE 0x4400ul
/** 32-bit addresses in the lower half of the address space, 4 KB pages, and nothing in the upper half */
#define TCR_VALUE (32ul | 1ul << 23)

// Linker symbols
extern char _start, __text_end, __rodata_end, _end;

/** The address space of the kernel. The others share its tables, except for the program's part */
static vm_space kernel_space;

/** Returns the table that the entry points to, creating it if needed. Returns NULL if out of memory */
static unsigned long *get_table(unsigned long *entry) {
    if (*entry & ENTRY_VALID) return (unsigned long *) (*entry & ENTRY_ADDRESS);
    unsigned long *table = page_alloc(); // zeroed, so nothing is mapped yet
    if (table != NULL) *entry = (unsigned long) table | ENTRY_VALID | ENTRY_TABLE;
    return table;
}

/** Maps the page or block at the given physical address. Returns false if out of memory */
static bool map(vm_space space, unsigned long address, unsigned long physical, unsigned long flags, bool block) {
    flags |= physical | ENTRY_VALID | ENTRY_ACCESSED;
    unsigned long *table = get_table(&space[address / LEVEL1_SIZE]);
    if (table == NULL) return false;
    unsigned long *entry = &table[address / LEVEL2_SIZE % NUM_ENTRIES];
    if (block) {
        *entry = flags;
        return true;
    }
    table = get_table(entry);
    if (table == NULL) return false;
    table[address / PAGE_SIZE % NUM_ENTRIES] = flags | ENTRY_TABLE;
    // The processor must see the new entry before the memory is used
    __asm__ volatile("dsb ishst\n isb");
    return true;
}

/** Maps whole pages in the kernel's part at their physical addresses, using blocks where they fit */
static bool map_kernel(unsigned long start, unsigned long end, unsigned long flags) {
    while (start < end) {
        bool block = start % LEVEL2_SIZE == 0 && end - start >= LEVEL2_SIZE;
        if (!map(kernel_space, start, start, flags, block)) return false;
        start += block ? LEVEL2_SIZE : PAGE_SIZE;
    }
    __asm__ volatile("dsb ishst\n isb");
    return true;
}

void vm_init() {
    unsigned long code = (unsigned long) &_start;
    unsigned long constants = (unsigned long) &__text_end;
    unsigned long data = (unsigned long) &__rodata_end;
    kernel_space = page_alloc();
    // This cannot run out of memory, since nothing else has used any yet
    map_kernel(code - KERNEL_STACK_SIZE, code, KERNEL_DATA);
    map_kernel(code, constants, KERNEL_CODE);
    map_kernel(constants, data, KERNEL_CONST);
    map_kernel(data, (unsigned long) &_end, KERNEL_DATA);
    map_kernel(DEVICES_START, DEVICES_START + DEVICES_SIZE, KERNEL_DEVICE);

    unsigned long control;
    __asm__ volatile(
        "msr mair_el1, %1\n"
        "msr tcr_el1, %2\n"
        "msr ttbr0_el1, %3\n"
        "isb\n"
        "tlbi vmalle1\n"
        "dsb nsh\n"
        "isb\n"
        "mrs %0, sctlr_el1\n"
        "orr %0, %0, #1\n"          // on
        "orr %0, %0, #(1 << 19)\n"  // never run code from writable memory
        "msr sctlr_el1, %0\n"
        "isb"
        : "=&r"(control)
        : "r"(MAIR_VALUE), "r"(TCR_VALUE), "r"(kernel_space)
        : "memory");
}

bool vm_map_kernel(unsigned long start, unsigned long size) {
    unsigned long end = (start + size + PAGE_SIZE - 1) / PAGE_SIZE * PAGE_SIZE;
    return map_kernel(start / PAGE_SIZE * PAGE_SIZE, end, KERNEL_DATA);
}

vm_space vm_create() {
    vm_space space = page_alloc();
    if (space != NULL) memcpy(space, kernel_space, NUM_LEVEL1_ENTRIES * sizeof(*space));
    return space;
}

void vm_free(vm_space space) {
    unsigned long *entry = &space[PROGRAM_SPACE_START / LEVEL1_SIZE];
    if (*entry & ENTRY_VALID) {
        unsigned long *level2 = get_table(entry);
        for (int i = 0; i < NUM_ENTRIES; i++) {
            if (!(level2[i] & ENTRY_VALID)) continue;
            unsigned long *level3 = get_table(&level2[i]);
            for (int j = 0; j < NUM_ENTRIES; j++) {
                if (level3[j] & ENTRY_OWNED) page_free((void *) (level3[j] & ENTRY_ADDRESS));
            }
            page_free(level3);
        }
        page_free(level2);
    }
    page_free(space);
}

void vm_switch(vm_space space) {
    if (space == NULL) space = kernel_space;
    // The processor remembers entries of the previous address space, so it has to forget those
    __asm__ volatile(
        "dsb ishst\n"
        "msr ttbr0_el1, %0\n"
        "isb\n"
        "tlbi vmalle1\n"
        "dsb nsh\n"
        "isb"
        :: "r"(space) : "memory");
}

void *vm_add_page(vm_space space, unsigned long address) {
    void *page = page_alloc();
    if (page == NULL) return NULL;
    if (!map(space, address, (unsigned long) page, PROGRAM_DATA, false)) {
        page_free(page);
        return NULL;
    }
    return page;
}

bool vm_share_page(vm_space space, unsigned long address, const void *page, bool executable) {
    return map(space, address, (unsigned long) page, executable ? PROGRAM_CODE : PROGRAM_CONST, false);
}

bool vm_program_can_access(unsigned long address, size_t size, bool write) {
    if (address < PROGRAM_SPACE_START || address > PROGRAM_SPACE_END) return false;
    if (size > PROGRAM_SPACE_END - address) return false;
    unsigned long end = address + size;
    for (unsigned long page = address / PAGE_SIZE * PAGE_SIZE; page < end; page += PAGE_SIZE) {
        // Asks the processor to look up the address as if the program had used it
        unsigned long result;
        bool enabled = interrupt_disable(); // another process could overwrite the result
        if (write) {
            __asm__ volatile("at s1e0w, %1\n isb\n mrs %0, par_el1" : "=r"(result) : "r"(page));
        } else {
            __asm__ volatile("at s1e0r, %1\n isb\n mrs %0, par_el1" : "=r"(result) : "r"(page));
        }
        interrupt_restore(enabled);
        if (result & 1) return false;
    }
    return true;
}

#endif
