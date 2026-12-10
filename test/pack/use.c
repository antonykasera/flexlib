/**
 * @file use.c
 * @brief One call into each library of the CMSIS-Pack build
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "fd_vec.h"
#include "fm_sqrt.h"
#include "fnn_quant.h"
#include "fu_crc.h"

int32_t flexlib_pack_use(const fm_q15 *x, uint32_t n) {
  return (int32_t)fu_crc32(0U, x, 2U * n) + fm_sqrt_q15(x[0]) +
         fd_rms_q15(x, n) + fnn_clamp_s8(x[1], 0, -128, 127);
}
