# flexlib: host tests, Arm cross-builds, lint, asm-audit and the bench firmware.

BUILD = build

ifeq ($(filter -j%,$(MAKEFLAGS)),)
MAKEFLAGS += -j$(shell nproc)
endif

ARM_CC      = arm-none-eabi-gcc
ARM_OBJCOPY = arm-none-eabi-objcopy
ARM_OBJDUMP = arm-none-eabi-objdump
ARM_SIZE    = arm-none-eabi-size
HOST_CC    ?= gcc
PYTHON     ?= python3

# all libraries, through the fragment consumers use
include flexlib.mk
LIB_SRCS = $(patsubst ./%,%,$(FLEXLIB_SRCS))
LIB_INC  = $(patsubst -I./%,-I%,$(FLEXLIB_CFLAGS))
# the libraries' private headers (fm_internal.h, fu_crc_tab.h), for tests and the bench
LIB_PRIV = -Iutils/src -Imath/src -Idsp/src

STD    = -std=c11
WARN   = -Wall -Wextra -Wshadow -Wconversion -Wsign-conversion -Wdouble-promotion
WERROR ?= -Werror

M3_FLAGS = -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
M4_FLAGS = -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16
M7_FLAGS = -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-d16
M0P_FLAGS = -mcpu=cortex-m0plus -mthumb -mfloat-abi=soft
M33_FLAGS = -mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16

all: check

check: host-test cross lint asm-audit cxx-check contract-check pdsc-check

include mk/host.mk
include mk/accuracy.mk
include mk/cross.mk
include mk/lint.mk
include mk/stack.mk
include mk/docs.mk
include mk/api.mk
include mk/cxx.mk
include mk/bench.mk
include mk/tables.mk
include mk/release.mk
include mk/cmake.mk
include mk/nn.mk
include mk/pio.mk
include mk/zephyr.mk
include mk/pack.mk

help:
	@echo "make [check]         host-test, cross, lint, asm-audit, cxx-check, contract-check, pdsc-check"
	@echo "make host-test       host tests, ASan + UBSan (HOST_CC=clang for the other compiler)"
	@echo "make exhaustive      all 32-bit inputs (exhaustive-slow: the text checks, ~13 min)"
	@echo "make accuracy        flexmath, flexdsp and CMSIS-DSP errors -> docs/accuracy.md"
	@echo "make cross           -Werror builds for Cortex-M0+, M3, M4, M7, M33"
	@echo "make lint            -Wpedantic on all sources, each header on its own"
	@echo "make stack           stack use of the public functions -> docs/results/stack.md"
	@echo "make asm-audit       the M3 / M4 disassembly against test/asm/audit*.txt"
	@echo "make cxx-check       the headers as C++11 and C++20, and a C++ link"
	@echo "make contract-check  the M7 / M33 code unchanged by -ffp-contract=fast"
	@echo "make docs-check      Doxygen over the documented headers, warnings as errors"
	@echo "make api             write api/flexlib.api, the public API baseline"
	@echo "make api-check       compare the API with api/flexlib.api and the last release"
	@echo "make size            flash / RAM per library object (M3, -O2)"
	@echo "make golden          bench hashes on the host -> bench/core/golden.c"
	@echo "make golden-san      the bench cases on the host, ASan + UBSan"
	@echo "make bench           the bench images (BENCH_SET=utils|math|struct|dsp|dsp2|...|dsp6|nn)"
	@echo "make bench-run       flash and read each image -> docs/results/f103.md"
	@echo "make bench-windows   the instructions each bench case times"
	@echo "make tables          regenerate the CRC and math tables"
	@echo "make deps            fetch flex, CMSIS-DSP and CMSIS-NN (bench, accuracy)"
	@echo "make dist            the release archive -> build/dist/flexlib-<version>.tar.gz"
	@echo "make consumer        a blank project builds against that archive"
	@echo "make cmake-check     a CMake project builds against it, host and Cortex-M3"
	@echo "make nn-check        flexnn against the TFLite interpreter (needs uv)"
	@echo "make nn-models       rewrite bench/models/ after a converter change (needs uv)"
	@echo "make nn-oldest       the converter's --check on Python 3.10 (needs uv)"
	@echo "make nn-cmsis        flexnn against CMSIS-NN, identical outputs (needs make deps)"
	@echo "make pio-check       the PlatformIO package, built for the host, M3 and M33 (needs uv)"
	@echo "make zephyr-check    the Zephyr module on QEMU, M3, M33 and M55 (needs uv, qemu-system-arm)"
	@echo "make pdsc            rewrite AntonyKasera.flexlib.pdsc after adding or removing source files"
	@echo "make pdsc-check      compare AntonyKasera.flexlib.pdsc with the tree"
	@echo "make pack            the CMSIS-Pack in build/dist"
	@echo "make pack-check      packchk and a cbuild of the pack for M3 and M33 (fetches CMSIS-Toolbox)"
	@echo "make clean"

# compile_commands.json for clangd (needs bear)
compdb:
	bear -- $(MAKE) -B cross host-test

clean:
	rm -rf $(BUILD)

.PHONY: all check help compdb clean
