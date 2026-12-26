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

# Runs spin, which never ends, and stops it with Ctrl-C once it has had time to start
stop_spin() {
    printf 'spin\r' >&3
    wait_for 'sos> spin.$'
    sleep 1
    # The s is typed while spin runs. Ctrl-C drops it
    printf 's\003' >&3
    wait_for '^^C'
    printf "echo $1\r" >&3
    wait_for "^$1"
}

wait_for 'sos> '
# Ctrl-C with no program running only drops the line
printf 'dropped' >&3
wait_for dropped
printf '\003' >&3
wait_for 'dropped^C'
stop_spin stopped
printf 'uptime\r' >&3
wait_for seconds
sleep 2
printf 'uptime\r' >&3
# \177 is what the backspace key sends. The one at the start has nothing to erase
printf 'helloworld\r\177echo one  twp\177o\rnope\rcrash\recho still here\rspin &\rspin&\recho not stuck\r' >&3
wait_for '^not stuck'
# The programs in the background keep running
stop_spin 'stopped again'
printf 'exit\r' >&3
wait_for Goodbye
kill $qemu
rm serial.in
cat serial.log
# The two uptimes must be at least two seconds apart, but not wildly more even on a slow machine
awk '/^Up / { n++; gap = $2 - last; last = $2 } END { exit !(n == 2 && gap >= 1.9 && gap <= 20) }' serial.log || {
    echo 'The timer is wrong'
    exit 1
}
# The uptimes depend on the machine, and the addresses in a crash message on the compiler
sed -E 's/^(  (instruction|called from|stack): +)0x[0-9a-f]+/\1ADDRESS/; s/^Up [0-9]+\.[0-9]{2} /Up TIME /' serial.log >serial.actual
{
    printf 'Welcome to sos! Type help to see what you can run\r\n'
    printf 'sos> dropped^C\r\n'
    printf 'sos> spin\r\n^C\r\nsos> echo stopped\r\nstopped\r\n'
    printf 'sos> uptime\r\nUp TIME seconds\r\nsos> uptime\r\nUp TIME seconds\r\n'
    printf 'sos> helloworld\r\nHello, world!\r\n'
    printf 'sos> echo one  twp\b \bo\r\none two\r\n'
    printf 'sos> nope\r\nnope: not found\r\n'
    printf 'sos> crash\r\n\r\ncrash (process 1) crashed: read from a misaligned address\r\n'
    printf '  address:     0x1\r\n  instruction: ADDRESS\r\n  called from: ADDRESS\r\n'
    printf '  stack:       ADDRESS\r\n  syndrome:    0x96000021\r\n'
    printf 'sos> echo still here\r\nstill here\r\n'
    printf 'sos> spin &\r\nsos> spin&\r\nsos> echo not stuck\r\nnot stuck\r\n'
    printf 'sos> spin\r\n^C\r\nsos> echo stopped again\r\nstopped again\r\n'
    printf 'sos> exit\r\nGoodbye\r\n'
} | diff - serial.actual
