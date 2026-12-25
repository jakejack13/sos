#include "io/uart.h"

#include "interrupt/interrupt.h"
#include "io/mmio.h"
#include "io/gpio.h"
#include "io/io.h"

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
    UART_MAX_QUEUE  = 16 * 1024,
};

/** What most terminals send for the backspace key */
#define DELETE 127

#define AUX_MU_BAUD(baud) ((AUX_UART_CLOCK/(baud*8))-1)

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

char uart_readbyte() {
    while (!uart_isreadbyteready());
    return (char) mmio_read(AUX_MU_IO_REG);
}

bool uart_readstring(char *buffer, size_t size) {
    size_t i = 0;
    while (1) {
        char c = uart_readbyte();
        if (c == '\n' || c == '\r') break;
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
