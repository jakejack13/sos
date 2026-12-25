# sos
Somewhat an Operating System, a minimalistic operating system designed to run on a Raspberry Pi 4

At the moment sos boots, runs its one built-in program (`helloworld`) as a process and stops. The interactive shell is not written yet.

## Running it as a normal program
This needs `clang` and `make`, on macOS or Linux (64-bit Intel or ARM):
```
make user
./kernel.bin
```
It should print:
```
Loading programs
Hello, world!
Done
```

`make test` runs the tests in `tests/` the same way.

## Running it on a Raspberry Pi 4
This needs `clang`, `ld.lld` and `llvm-objcopy`. On macOS use `brew install llvm lld`, and on Debian or Ubuntu use `apt install clang lld llvm`.
```
make kernel
```

To try the image without a Raspberry Pi, use QEMU 9.0 or newer. sos uses the second serial port:
```
qemu-system-aarch64 -M raspi4b -display none -serial null -serial stdio -kernel kernel8.img
```
Press Ctrl-C to quit.

On a real Raspberry Pi 4, copy `kernel8.img` to the boot partition of an SD card that has the Raspberry Pi firmware on it, and add `core_freq_min=500` to `config.txt` so that the serial speed is right. Output goes to the serial port on GPIO 14 and 15 at 115200 baud.

If the tools are not found, pass their directory: `make kernel LLVMPATH=/path/to/llvm/bin`.

## Configuration
`include/config.h` selects what sos does after booting.
