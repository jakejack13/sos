# sos
Somewhat an Operating System, a minimalistic operating system designed to run on a Raspberry Pi 4

sos boots into a small interactive shell that runs its built-in programs as processes. Type a program's name and its arguments, separated by spaces:
```
Welcome to sos! Type help to see what you can run
sos> helloworld
Hello, world!
sos> echo one two
one two
sos> exit
Goodbye
```

`help` lists the programs and `exit` stops sos. To add a program, write its entrypoint in `src/apps/`, declare it in `include/apps/apps.h` and add it to the list in `src/proc/process.c`.

End a line with `&` to run a program in the background and get the prompt back right away. On the Raspberry Pi, `spin &` runs a program that never ends, and the shell keeps working.

Press Ctrl-C to stop the running program and get the prompt back, or to drop the line you are typing. It does not stop programs in the background. When sos runs as a normal program, Ctrl-C ends all of sos instead.

## Running it as a normal program
This needs `clang` and `make`, on macOS or Linux (64-bit Intel or ARM):
```
make user
./kernel.bin
```
`make test` builds the same way and runs the tests in `tests/`.

## Running it on a Raspberry Pi 4
This needs `clang`, `ld.lld` and `llvm-objcopy`. On macOS use `brew install llvm lld`, and on Debian or Ubuntu use `apt install clang lld llvm`.
```
make kernel
```

To try the image without a Raspberry Pi, use QEMU 9.0 or newer. sos uses the second serial port:
```
qemu-system-aarch64 -M raspi4b -display none -serial null -serial mon:stdio -kernel kernel8.img
```
Press Ctrl-A and then X to quit. Ctrl-C goes to sos.

On a real Raspberry Pi 4, copy `kernel8.img` to the boot partition of an SD card that has the Raspberry Pi firmware on it, and add `core_freq_min=500` to `config.txt` so that the serial speed is right. The shell is on the serial port on GPIO 14 and 15 at 115200 baud.

If the tools are not found, pass their directory: `make kernel LLVMPATH=/path/to/llvm/bin`.

### When something crashes
If a program crashes, sos prints what went wrong and where, ends the program and goes back to the shell. The `crash` program shows this. If the kernel itself crashes, sos prints the same details and stops.

To see which function an address in the message belongs to, look it up in the build that crashed: `llvm-symbolizer --obj=kernel8.elf 0x80a40`.

## Interrupts
Devices can interrupt the running code to ask for attention. `interrupt_register` in `include/interrupt/interrupt.h` sets the function that handles an interrupt. The timer uses it 100 times a second. Each time, sos switches to the next process that is ready to run, so one that never ends cannot hold up the others. The `uptime` program shows how long the timer has been running.

The serial port interrupts when a key is pressed. sos keeps up to 1024 characters that no program has read yet, so you can type the next command while one is running.

## Configuration
`include/config.h` selects what sos does after booting.
