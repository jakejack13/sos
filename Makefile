# Targets:
#   make kernel  - builds kernel8.img, which runs on a Raspberry Pi 4
#   make user    - builds kernel.bin, which runs as a normal program on macOS or Linux
#   make test    - builds and runs the tests as a normal program
#   make clean   - removes everything that was built

CFILES = $(wildcard src/*/*.c)
SFILES = $(wildcard src/*/*.S)
KERNEL_OBJS = $(CFILES:src/%.c=build/kernel/%.co) $(SFILES:src/%.S=build/kernel/%.ao)
USER_OBJS = $(CFILES:src/%.c=build/user/%.co) $(SFILES:src/%.S=build/user/%.ao)
TEST_OBJS = $(filter-out build/user/exe/main.co,$(USER_OBJS)) build/user/tests/main.co

# The kernel needs a full LLVM toolchain. Homebrew keeps its copy off the PATH, so look there first,
# then ask llvm-config, then fall back to the PATH. Override with `make kernel LLVMPATH=/some/bin`.
LLVMPATH ?= $(wildcard /opt/homebrew/opt/llvm/bin /opt/homebrew/opt/lld/bin /usr/local/opt/llvm/bin /usr/local/opt/lld/bin) \
	$(shell llvm-config --bindir 2>/dev/null)
find_tool = $(firstword $(wildcard $(addsuffix /$(1),$(LLVMPATH))) $(1))

COMMON_FLAGS = -std=gnu17 -Wall -MMD -MP -Iinclude

KERNEL_CC = $(call find_tool,clang)
KERNEL_LD = $(call find_tool,ld.lld)
KERNEL_OBJCOPY = $(call find_tool,llvm-objcopy)
# The MMU is off, so unaligned accesses would fault
KERNEL_FLAGS = $(COMMON_FLAGS) --target=aarch64-elf -ffreestanding -nostdinc \
	-mcpu=cortex-a72 -mgeneral-regs-only -mno-unaligned-access
KERNEL_LDFLAGS = -m aarch64elf -nostdlib -T link.ld --strip-all

USER_CC = clang
# sos defines its own malloc, memcpy, etc. Hidden visibility stops the host's libc from using them.
USER_FLAGS = $(COMMON_FLAGS) -g -DUSER=1 -fno-builtin -fvisibility=hidden

.PHONY: kernel user test clean

kernel: kernel8.img

user: kernel.bin

test: build/tests.bin kernel.bin
	./build/tests.bin
	./tests/shell.sh

kernel8.img: $(KERNEL_OBJS) link.ld
	$(KERNEL_LD) $(KERNEL_LDFLAGS) $(KERNEL_OBJS) -o kernel8.elf
	$(KERNEL_OBJCOPY) -O binary kernel8.elf $@

kernel.bin: $(USER_OBJS)
	$(USER_CC) $(USER_OBJS) -o $@

build/tests.bin: $(TEST_OBJS)
	$(USER_CC) $(TEST_OBJS) -o $@

build/kernel/%.co: src/%.c Makefile
	@mkdir -p $(@D)
	$(KERNEL_CC) $(KERNEL_FLAGS) -c $< -o $@

build/kernel/%.ao: src/%.S Makefile
	@mkdir -p $(@D)
	$(KERNEL_CC) $(KERNEL_FLAGS) -c $< -o $@

build/user/%.co: src/%.c Makefile
	@mkdir -p $(@D)
	$(USER_CC) $(USER_FLAGS) -c $< -o $@

build/user/tests/%.co: tests/%.c Makefile
	@mkdir -p $(@D)
	$(USER_CC) $(USER_FLAGS) -c $< -o $@

build/user/%.ao: src/%.S Makefile
	@mkdir -p $(@D)
	$(USER_CC) $(USER_FLAGS) -c $< -o $@

clean:
	rm -rf build kernel8.elf kernel8.img kernel.bin

-include $(addsuffix .d,$(basename $(KERNEL_OBJS) $(USER_OBJS) $(TEST_OBJS)))
