#!/bin/sh
# Boots kernel8.img on an emulated Raspberry Pi 4 and checks that it runs to the end
timeout 60 qemu-system-aarch64 -M raspi4b -display none -monitor none \
    -serial null -serial file:serial.log -kernel kernel8.img &
qemu=$!

for _ in $(seq 50); do
    grep -q '^Done' serial.log 2>/dev/null && break
    sleep 1
done
kill $qemu
cat serial.log
printf 'Loading programs\r\nHello, world!\r\nDone\r\n' | cmp - serial.log
