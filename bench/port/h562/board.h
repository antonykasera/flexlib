/**
 * @file board.h
 * @brief Bench board: STM32H562VG (WeAct), 8 MHz crystal
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef BOARD_H
#define BOARD_H

#include "stm32h562xx.h"

#define BENCH_BOARD "STM32H562 @ 250 MHz"
#define BENCH_COLD_NOTE                                                        \
  "Samples start from an invalidated instruction cache, and the function's " \
  "code and its tables in flash are fetched from flash."

#endif /* BOARD_H */
