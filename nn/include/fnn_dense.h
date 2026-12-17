/**
 * @file fnn_dense.h
 * @brief Fully connected layers
 *
 * Output o is $sum_i (x_i - z_x) w_{o,i} + b_o$, requantised, and matches
 * TFLite's reference kernel in the build's rounding mode. fnn_fold_bias_s8()
 * folds the input zero point into the bias once. The weights stay in TFLite's
 * row order, or fnn_dense_pack_s8() reorders them once for the faster kernel.
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FNN_DENSE_H
#define FNN_DENSE_H

#include "fnn_types.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** A fully connected layer. */
typedef struct {
  const int8_t *w;  /**< weights, in rows or packed */
  const int32_t *b; /**< `n_out` biases from fnn_fold_bias_s8() */
  uint32_t n_in;    /**< inputs */
  uint32_t n_out;   /**< outputs */
  uint32_t packed;  /**< 1 when w comes from fnn_dense_pack_s8(), else 0 */
  FNN_Quant q;      /**< one multiplier, or one per output */
  FNN_Out o;        /**< output zero point and clamp */
} FNN_Dense;

/** Run the layer on `n_in` inputs, writing `n_out` outputs to y, which must
 * not be x. */
void fnn_dense_s8(const FNN_Dense *l, const int8_t *x, int8_t *y);

/**
 * Reorder `n_out` rows of `n_in` weights for the faster kernel. The order is
 * flexnn's own and may change between versions; keep the rows and pack again.
 *
 * @param w      `n_out` rows of `n_in` weights
 * @param n_in   inputs
 * @param n_out  outputs
 * @param packed the same number of bytes, 4-byte aligned; not w
 */
void fnn_dense_pack_s8(const int8_t *w, uint32_t n_in, uint32_t n_out,
                       int8_t *packed);

/** The version of the C fnn_tflite.py writes, raised when C from an earlier
 * converter must be converted again. */
#define FNN_LAYOUT_VERSION 3

/**
 * Fold the input zero point into the biases: `b_out[o] = b[o] - zx sum w[o]`.
 * Wrapping arithmetic keeps the kernel's sums exact when the layer's true
 * output sum fits int32.
 *
 * @param w     `n_out` rows of `n_in` weights, before packing
 * @param n_in  inputs
 * @param n_out outputs
 * @param b     the model's biases, or NULL for none
 * @param zx    input zero point
 * @param b_out `n_out` folded biases; may be b
 */
void fnn_fold_bias_s8(const int8_t *w, uint32_t n_in, uint32_t n_out,
                      const int32_t *b, int32_t zx, int32_t *b_out);

#ifdef __cplusplus
}
#endif

#endif /* FNN_DENSE_H */
