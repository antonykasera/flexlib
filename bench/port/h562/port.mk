# The bench on a WeAct STM32H562VG board with an 8 MHz crystal, reporting over RTT

CMSIS_CORE_DIR ?= third_party/cmsis-core
CMSIS_H5_DIR   ?= third_party/cmsis-device-h5

BENCH_CPU       = $(M33_FLAGS)
BENCH_TITLE     = STM32H562VG (WeAct)
BENCH_REPORT   ?= rtt
BENCH_OPENOCD  ?= -f bench/port/h562/openocd.cfg
# OpenOCD 0.12 has no flash driver for the H5
BENCH_FLASH    ?= st-flash --reset write
BENCH_PORT_DEFS = -DSTM32H562xx \
                  -DBENCH_CRC_ENR=0x44020C88U -DBENCH_CRC_EN_BIT=12U
BENCH_PORT_SRCS = $(BENCH_PORTDIR)/port.c
BENCH_GOLDEN    = bench/core/golden_fpu.c
BENCH_PORT_INC  = -isystem $(CMSIS_CORE_DIR)/CMSIS/Core/Include \
                  -isystem $(CMSIS_H5_DIR)/Include
BENCH_STARTUP   = $(CMSIS_H5_DIR)/Source/Templates/gcc/startup_stm32h562xx.s

ifneq ($(BENCH_REPORT),rtt)
$(error BENCH_TARGET=h562 reports over RTT only)
endif
ifeq ($(and $(wildcard $(CMSIS_CORE_DIR)/CMSIS/Core/Include/core_cm33.h),$(wildcard $(CMSIS_H5_DIR)/Include/stm32h562xx.h)),)
BENCH_MISSING = $(CMSIS_CORE_DIR) or $(CMSIS_H5_DIR) is missing: make deps
endif
