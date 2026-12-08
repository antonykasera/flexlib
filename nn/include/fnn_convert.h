/**
 * @file fnn_convert.h
 * @brief A model's inputs and outputs: q15, q31 and float to int8 and back
 *
 * Quantisation computes $round(x / s) + z$ and dequantisation $s (q - z)$, for
 * the tensor's scale s and zero point z in $[-128, 127]$. The integer
 * functions take the scale as a multiplier from fnn_quant_from_scale():
 * $2^{-15} / s$ for a q15 input, $2^{-31} / s$ for q31, $1 / s$ for float and
 * $2^{15} s$ for a q15 output. They round as `FNN_ROUNDING` selects and
 * saturate.
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FNN_CONVERT_H
#define FNN_CONVERT_H

#include "fnn_types.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Quantise n q15 values with the multiplier for $2^{-15} / s$. */
void fnn_quantize_q15_s8(const int16_t *x, int8_t *y, uint32_t n, int32_t mult,
                         int32_t rsh, int32_t zp);

/** Quantise n q31 values with the multiplier for $2^{-31} / s$. */
void fnn_quantize_q31_s8(const int32_t *x, int8_t *y, uint32_t n, int32_t mult,
                         int32_t rsh, int32_t zp);

/**
 * Quantise n floats with the multiplier for $1 / s$, rounding once from the
 * exact product. Infinities saturate, and a NaN gives -128.
 */
void fnn_quantize_f32_s8(const float *x, int8_t *y, uint32_t n, int32_t mult,
                         int32_t rsh, int32_t zp);

/** Dequantise n values to q15 with the multiplier for $2^{15} s$. */
void fnn_dequantize_s8_q15(const int8_t *x, int16_t *y, uint32_t n,
                           int32_t mult, int32_t rsh, int32_t zp);

/**
 * Dequantise n values to float: $s (q - z)$, rounded once to nearest, ties to
 * even, the same value the float multiply gives.
 *
 * @param x  n values
 * @param y  n floats
 * @param n  the count
 * @param s  the scale, $> 0$ and finite
 * @param zp the zero point, $[-128, 127]$
 */
void fnn_dequantize_s8_f32(const int8_t *x, float *y, uint32_t n, float s,
                           int32_t zp);

#ifdef __cplusplus
}
#endif

#endif /* FNN_CONVERT_H */
