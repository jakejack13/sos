#include "io/uart.h"

#include "interrupt/interrupt.h"
#include "io/mmio.h"
#include "io/gpio.h"
#include "io/io.h"
#include "proc/scheduler.h"

static struct iostream uart_io;

enum aux_addresses {
    AUX_BASE        = PERIPHERAL_BASE + 0x215000,
    AUX_ENABLES     = AUX_BASE + 4,
    AUX_MU_IO_REG   = AUX_BASE + 64,
    AUX_MU_IER_REG  = AUX_BASE + 68,
    AUX_MU_IIR_REG  = AUX_BASE + 72,
    AUX_MU_LCR_REG  = AUX_BASE + 76,
    AUX_MU_MCR_REG  = AUX_BASE + 80,
    AUX_MU_LSR_REG  = AUX_BASE + 84,
    AUX_MU_CNTL_REG = AUX_BASE + 96,
    AUX_MU_BAUD_REG = AUX_BASE + 104,
};

enum uart_consts {
    AUX_UART_CLOCK  = 500000000,
    UART_MAX_QUEUE  = 1024,
    /** The interrupt shared by the mini UART and the two SPI controllers next to it, which sos does not use */
    AUX_INTERRUPT   = 125,
};

/** What most terminals send for the backspace key */
#define DELETE 127
/** What terminals send for Ctrl-C */
#define CTRL_C 3

#define AUX_MU_BAUD(baud) ((AUX_UART_CLOCK/(baud*8))-1)

/** The bytes that have been received but not read, as a ring buffer. Interrupts must be disabled to use it */
static char received[UART_MAX_QUEUE];
/** The position of the oldest byte in the buffer */
static size_t received_start;
/** The number of bytes in the buffer */
static size_t received_size;

static void handle_interrupt();

void uart_init() {
    mmio_write(AUX_ENABLES, 0b1); //enable mini UART
    mmio_write(AUX_MU_IER_REG, 0b0);
    mmio_write(AUX_MU_CNTL_REG, 0b0);
    mmio_write(AUX_MU_LCR_REG, 0b11); //8 bits
    mmio_write(AUX_MU_MCR_REG, 0b0);
    mmio_write(AUX_MU_IER_REG, 0b0);
    mmio_write(AUX_MU_IIR_REG, 0b00000110); //disable interrupts
    mmio_write(AUX_MU_BAUD_REG, AUX_MU_BAUD(115200));
    gpio_use_as_alt5(14);
    gpio_use_as_alt5(15);
    mmio_write(AUX_MU_CNTL_REG, 0b11); //enable RX/TX
    interrupt_register(AUX_INTERRUPT, handle_interrupt);
    // Bit 0 is for received bytes. The datasheet's errata say that bits 2 and 3 are needed for any interrupt
    mmio_write(AUX_MU_IER_REG, 0b1101);
}

static unsigned int uart_iswritebyteready() { 
    return mmio_read(AUX_MU_LSR_REG) & 0x20; 
}

static unsigned int uart_isreadbyteready() {
    return mmio_read(AUX_MU_LSR_REG) & 0x01;
}

void uart_writebyte(char c) {
    bool written = false;
    while (!written) {
        // Otherwise another process could fill the last free spot between the check and the write
        bool enabled = interrupt_disable();
        if (uart_iswritebyteready()) {
            mmio_write(AUX_MU_IO_REG, (unsigned int)c);
            written = true;
        }
        interrupt_restore(enabled);
    }
}

void uart_writestring(const char *buffer) {
    while (*buffer) {
       if (*buffer == '\n') uart_writebyte('\r');
       uart_writebyte(*buffer++);
    }
}

/** Moves all bytes that have arrived to the buffer, which also ends the interrupt */
static void handle_interrupt() {
    while (uart_isreadbyteready()) {
        char c = (char) mmio_read(AUX_MU_IO_REG);
        if (c == CTRL_C) {
            received_size = 0; // what was typed before it no longer matters
            if (scheduler_interrupt_foreground()) {
                uart_writestring("^C\n");
                continue;
            }
        }
        if (received_size == UART_MAX_QUEUE) continue; // full, so the byte is lost
        received[(received_start + received_size++) % UART_MAX_QUEUE] = c;
    }
}

char uart_readbyte() {
    bool enabled = interrupt_disable();
    while (received_size == 0) {
        // Interrupts stay disabled from the check until this sleeps, so that a byte cannot arrive in between
        scheduler_yield();
        interrupt_restore(enabled);
        interrupt_disable();
    }
    char c = received[received_start];
    received_start = (received_start + 1) % UART_MAX_QUEUE;
    received_size--;
    interrupt_restore(enabled);
    return c;
}

bool uart_readstring(char *buffer, size_t size) {
    size_t i = 0;
    while (1) {
        char c = uart_readbyte();
        if (c == '\n' || c == '\r') break;
        if (c == CTRL_C) {
            uart_writestring("^C");
            i = 0;
            break;
        }
        if (c == '\b' || c == DELETE) {
            if (i == 0) continue;
            i--;
            uart_writestring("\b \b");
        } else if (c >= ' ' && c <= '~' && i + 1 < size) {
            buffer[i++] = c;
            uart_writebyte(c);
        }
    }
    uart_writestring("\n");
    if (size > 0) buffer[i] = '\0';
    return true;
}

struct iostream *uart_iostream() {
    uart_io.init = uart_init;
    uart_io.getc = uart_readbyte;
    uart_io.gets = uart_readstring;
    uart_io.printc = uart_writebyte;
    uart_io.prints = uart_writestring;
    return &uart_io;
}
