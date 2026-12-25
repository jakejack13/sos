#include "interrupt/interrupt.h"

#ifndef USER

#include "io/mmio.h"
#include "proc/scheduler.h"

/** Registers of the interrupt controller, a GIC-400. The distributor decides which interrupts can arrive
 * and the CPU interface is how a core finds out which one did */
enum gic_addresses {
    GICD_BASE       = 0xFF841000,
    GICD_CTLR       = GICD_BASE + 0x000,
    GICD_ISENABLER  = GICD_BASE + 0x100,
    GICC_BASE       = 0xFF842000,
    GICC_CTLR       = GICC_BASE + 0x00,
    GICC_PMR        = GICC_BASE + 0x04,
    GICC_IAR        = GICC_BASE + 0x0C,
    GICC_EOIR       = GICC_BASE + 0x10,
};

/** The bits of the acknowledge register that hold the interrupt's id */
#define IAR_ID_MASK 0x3FF

/** The handler of each interrupt */
static void (*handlers[NUM_INTERRUPTS])();

void interrupt_init() {
    mmio_write(GICD_CTLR, 1);
    mmio_write(GICC_PMR, 0xFF); // let interrupts of every priority through
    mmio_write(GICC_CTLR, 1);
}

void interrupt_register(unsigned int id, void (*handler)()) {
    handlers[id] = handler;
    mmio_write(GICD_ISENABLER, 1u << id); // zeros have no effect
}

void interrupt_enable() {
    __asm__ volatile("msr daifclr, #2" ::: "memory");
}

bool interrupt_disable() {
    unsigned long mask;
    __asm__ volatile("mrs %0, daif\n msr daifset, #2" : "=r"(mask) :: "memory");
    return (mask & (1 << 7)) == 0;
}

void interrupt_restore(bool enabled) {
    if (enabled) interrupt_enable();
}

/** Called by vectors.S when an interrupt arrives */
void interrupt_handle() {
    unsigned int acknowledged = mmio_read(GICC_IAR);
    unsigned int id = acknowledged & IAR_ID_MASK;
    if (id >= NUM_INTERRUPTS) return; // the interrupt went away before it was acknowledged
    handlers[id]();
    // The device must have stopped asking before the interrupt ends, or it would arrive again
    __asm__ volatile("dsb sy");
    mmio_write(GICC_EOIR, acknowledged);
    // Last, as another process may run for a while before this returns
    scheduler_switch_if_due();
}

#else

// The host's interrupts never reach sos, so processes only switch when they ask to

void interrupt_enable() {}

bool interrupt_disable() {
    return false;
}

void interrupt_restore(bool enabled) {}

#endif
