/**
 * @file fnn_quant.h
 * @brief Requantisation: turning a layer's int32 sums into int8 outputs
 *
 * Each sum is multiplied by the layer's scale, $mult 2^{-32 - rsh}$, and
 * rounded once from the exact product (twice under `FNN_ROUND_GEMMLOWP`).
 * Then the output zero point is added and the result clamped. All inputs have
 * a defined result. Where TFLite's arithmetic would overflow int32, flexnn
 * saturates.
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FNN_QUANT_H
#define FNN_QUANT_H

#include "fnn_types.h"
#include "fx_arch.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @cond */
/* FNN_RULE_FC is how this build rounds fully connected layers, and FNN_RULE
 * the other layers. */
#if FNN_ROUNDING == FNN_ROUND_TFLITE
#define FNN_RULE_FC FNN_ROUND_AWAY
#define FNN_RULE FNN_ROUND_GEMMLOWP
#else
#define FNN_RULE_FC FNN_ROUNDING
#define FNN_RULE FNN_ROUNDING
#endif

int32_t fnn_requant_wide_up(int32_t acc, int32_t mult, int32_t rsh);
int32_t fnn_requant_wide_away(int32_t acc, int32_t mult, int32_t rsh);
int32_t fnn_requant_wide_gemmlowp(int32_t acc, int32_t mult, int32_t rsh);

FX_INLINE int32_t fnn_requant_as(int32_t acc, int32_t mult, int32_t rsh,
                                 int mode) {
  if (FX_UNLIKELY(rsh < 0)) {
    return mode == FNN_ROUND_GEMMLOWP ? fnn_requant_wide_gemmlowp(acc, mult, rsh)
           : mode == FNN_ROUND_AWAY   ? fnn_requant_wide_away(acc, mult, rsh)
                                      : fnn_requant_wide_up(acc, mult, rsh);
  }
  uint32_t s = (uint32_t)rsh;
  if (mode == FNN_ROUND_GEMMLOWP) {
    /* gemmlowp's doubling multiply rounds ties up, and its division by
     * 2^(rsh + 1) rounds them away from zero */
    int32_t v = (int32_t)(fx_smlal(1LL << 30, acc, mult) >> 31);
    uint32_t mask = (2U << s) - 1U;
    uint32_t thr = (mask >> 1) + (uint32_t)(v < 0);
    return (v >> (s + 1U)) + (int32_t)(((uint32_t)v & mask) > thr);
  }
  /* starting the sum at half a final step leaves the high word, shifted by
   * rsh, already rounded */
  uint64_t r =
      ((uint64_t)((1U << s) >> 1) << 32) | (s == 0U ? 0x80000000U : 0U);
  if (mode == FNN_ROUND_AWAY) {
    /* one less makes negative ties round down */
    r += (uint64_t)(int64_t)(acc >> 31);
  }
  return (int32_t)(fx_smlal((int64_t)r, acc, mult) >> 32) >> s;
}
/** @endcond */

/**
 * Scale a sum by $mult 2^{-32 - rsh}$ and round it as `FNN_ROUNDING` says,
 * which under `FNN_ROUND_TFLITE` is the rule for all layers but fully
 * connected ones.
 *
 * @param acc  the int32 sum
 * @param mult $[0, 2^{31})$
 * @param rsh  $[-31, 30]$; below 0 (a scale of $1/2$ or more) it takes a
 *             slower path
 */
FX_INLINE int32_t fnn_requant(int32_t acc, int32_t mult, int32_t rsh) {
  return fnn_requant_as(acc, mult, rsh, FNN_RULE);
}

/** Add the zero point to v and clamp the result to $[lo, hi]$, for all int32
 * v. */
FX_INLINE int8_t fnn_clamp_s8(int32_t v, int32_t zp, int32_t lo, int32_t hi) {
  v = v < lo - zp ? lo - zp : v;
  v = v > hi - zp ? hi - zp : v;
  return (int8_t)(v + zp);
}

/**
 * Requantise n sums into int8 outputs.
 *
 * @param acc int32 sums, channel-minor: `acc[i]` is channel `i % q->n`
 * @param y   n outputs
 * @param n   a multiple of `q->n`
 * @param q   multipliers
 * @param o   zero point and clamp
 */
void fnn_requant_s8(const int32_t *acc, int8_t *y, uint32_t n,
                    const FNN_Quant *q, const FNN_Out *o);

/**
 * Find the multiplier for a real scale. The result equals TFLite's
 * `QuantizeMultiplier`, and a layer you build by hand matches a converted
 * model. Scales below $2^{-32}$ give a zero multiplier and scales of $2^{30}$
 * or more the largest one. Call it at setup rather than per sample: it uses
 * floating point.
 *
 * @param scale $>= 0$, finite
 * @param mult  the multiplier
 * @param rsh   its shift
 * @return `FNN_ERR_QUANT` for a negative or non-finite scale
 */
FNN_Status fnn_quant_from_scale(double scale, int32_t *mult, int8_t *rsh);

/**
 * Convert TFLite's `(quantized_multiplier, shift)` pair to flexnn's form.
 *
 * @param tfl_mult $[0, 2^{31})$
 * @param tfl_shift $[-31, 30]$
 * @param mult  the multiplier
 * @param rsh   $-1 - shift$
 * @return `FNN_ERR_QUANT` when either is out of range
 */
FNN_Status fnn_quant_from_tflite(int32_t tfl_mult, int32_t tfl_shift,
                                 int32_t *mult, int8_t *rsh);

#ifdef __cplusplus
}
#endif

#endif /* FNN_QUANT_H */
