#include "io/mmio.h"

void mmio_write(long reg, unsigned int val) { 
    *(volatile unsigned int *)reg = val; 
}

unsigned int mmio_read(long reg) { 
    return *(volatile unsigned int *)reg; 
}

void mmio_barrier() {
#ifndef USER
    __asm__ volatile("dsb sy" ::: "memory");
#endif
}
