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
    for _ in $(seq 500); do
        grep -q "$1" serial.log && return
        sleep 0.1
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

# Ways to break the rules that keep programs apart from the kernel, and the message for each
ways='kernel peek device jump code data stack print input interrupts'
message() {
    case $1 in
        kernel|device|code|stack) echo 'wrote to a bad address' ;;
        peek) echo 'read from a bad address' ;;
        jump|data) echo 'jumped to a bad address' ;;
        print|input) echo 'gave the kernel a bad address' ;;
        interrupts) echo 'used an instruction that only the kernel can use' ;;
    esac
}
# The address that the program was not allowed to use. The ones within the program depend on the compiler
address() {
    case $1 in
        kernel|peek|jump|print) echo 0x80000 ;;
        device) echo 0xfe215040 ;;
        *) echo PROGRAM ;;
    esac
}

wait_for 'sos> '
# Ctrl-C with no program running only drops the line
printf 'dropped' >&3
wait_for dropped
printf '\003' >&3
wait_for 'dropped^C'
stop_spin stopped
# These use the same addresses while the others run. Each takes three seconds, so all are typed before the
# first one prints, and they end in the order they started
printf 'memtest a &\r' >&3
wait_for 'memtest a'
sleep 0.3
printf 'memtest b &\r' >&3
wait_for 'memtest b'
sleep 0.3
printf 'memtest c\r' >&3
for way in $ways; do
    printf "crash $way\recho after $way\r" >&3
    wait_for "^after $way"
done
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
sed -E 's/^(  (instruction|called from|stack): +)0x[0-9a-f]+/\1ADDRESS/
    s/^(  address: +)0x800[01][0-9a-f]{4}\r/\1PROGRAM\r/
    /^  syndrome: +0x92000007/! s/^(  syndrome: +)0x[0-9a-f]+/\1SYNDROME/
    s/^Up [0-9]+\.[0-9]{2} /Up TIME /' serial.log >serial.actual
{
    printf 'Welcome to sos! Type help to see what you can run\r\n'
    printf 'sos> dropped^C\r\n'
    printf 'sos> spin\r\n^C\r\nsos> echo stopped\r\nstopped\r\n'
    printf 'sos> memtest a &\r\nsos> memtest b &\r\nsos> memtest c\r\n'
    printf 'Memory intact\r\nMemory intact\r\nMemory intact\r\n'
    for way in $ways; do
        printf "sos> crash $way\r\n\r\ncrash (process 1) crashed: $(message $way)\r\n"
        [ $way = interrupts ] || printf "  address:     $(address $way)\r\n"
        printf '  instruction: ADDRESS\r\n  called from: ADDRESS\r\n  stack:       ADDRESS\r\n'
        printf "  syndrome:    SYNDROME\r\nsos> echo after $way\r\nafter $way\r\n"
    done
    printf 'sos> uptime\r\nUp TIME seconds\r\nsos> uptime\r\nUp TIME seconds\r\n'
    printf 'sos> helloworld\r\nHello, world!\r\n'
    printf 'sos> echo one  twp\b \bo\r\none two\r\n'
    printf 'sos> nope\r\nnope: not found\r\n'
    printf 'sos> crash\r\n\r\ncrash (process 1) crashed: read from a bad address\r\n'
    printf '  address:     0x1\r\n  instruction: ADDRESS\r\n  called from: ADDRESS\r\n'
    printf '  stack:       ADDRESS\r\n  syndrome:    0x92000007\r\n'
    printf 'sos> echo still here\r\nstill here\r\n'
    printf 'sos> spin &\r\nsos> spin&\r\nsos> echo not stuck\r\nnot stuck\r\n'
    printf 'sos> spin\r\n^C\r\nsos> echo stopped again\r\nstopped again\r\n'
    printf 'sos> exit\r\nGoodbye\r\n'
} | diff - serial.actual
