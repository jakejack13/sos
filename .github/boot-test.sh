#!/bin/sh
# Boots kernel8.img on an emulated Raspberry Pi 4, types into its shell and checks what it prints
rm -f serial.in serial.log
mkfifo serial.in
timeout 60 qemu-system-aarch64 -M raspi4b -display none -monitor none \
    -serial null -serial stdio -kernel kernel8.img <serial.in >serial.log &
qemu=$!
exec 3>serial.in

# Waits until the log contains the given text
wait_for() {
    for _ in $(seq 50); do
        grep -q "$1" serial.log && return
        sleep 1
    done
}

wait_for 'sos> '
# \177 is what the backspace key sends. The one at the start has nothing to erase
printf 'helloworld\r\177echo one  twp\177o\rnope\rcrash\recho still here\rexit\r' >&3
wait_for Goodbye
kill $qemu
rm serial.in
cat serial.log
# The addresses in a crash message depend on the compiler
sed -E 's/^(  (instruction|called from|stack): +)0x[0-9a-f]+/\1ADDRESS/' serial.log >serial.actual
{
    printf 'Welcome to sos! Type help to see what you can run\r\n'
    printf 'sos> helloworld\r\nHello, world!\r\n'
    printf 'sos> echo one  twp\b \bo\r\none two\r\n'
    printf 'sos> nope\r\nnope: not found\r\n'
    printf 'sos> crash\r\n\r\ncrash (process 1) crashed: read from a misaligned address\r\n'
    printf '  address:     0x1\r\n  instruction: ADDRESS\r\n  called from: ADDRESS\r\n'
    printf '  stack:       ADDRESS\r\n  syndrome:    0x96000021\r\n'
    printf 'sos> echo still here\r\nstill here\r\n'
    printf 'sos> exit\r\nGoodbye\r\n'
} | diff - serial.actual
