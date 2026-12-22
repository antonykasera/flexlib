/**
 * @file fnn_types.h
 * @brief Status codes, rounding modes and a layer's output parameters
 *
 * A flexnn tensor is int8 with a scale and a zero point: a value q stands for
 * $s (q - z)$. All layers end by turning their int32 sums into int8.
 * FNN_Quant holds the multiplier of each channel, and FNN_Out the zero point
 * and the clamp.
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FNN_TYPES_H
#define FNN_TYPES_H

#include <stdint.h>

/** @name Rounding modes
 * The build selects one through `FNN_ROUNDING`. The modes differ in how a
 * sum is requantised, by at most 1 in a layer.
 * @{ */
/** Round once, ties up. The default, and CMSIS-NN's rounding when it is
 * built with `CMSIS_NN_USE_SINGLE_ROUNDING`. */
#define FNN_ROUND_UP 0
/** Round once, ties away from zero. This is the TFLite interpreter's
 * reference fully connected kernel. */
#define FNN_ROUND_AWAY 1
/** Round twice, with gemmlowp's arithmetic. CMSIS-NN's default build, TFLite
 * Micro on Cortex-M and the TFLite interpreter's reference convolution all
 * round this way. */
#define FNN_ROUND_GEMMLOWP 2
/** Round fully connected layers as `FNN_ROUND_AWAY` and the other layers as
 * `FNN_ROUND_GEMMLOWP`, the rules of the TFLite interpreter's reference
 * kernels. With the multipliers fnn_tflite.py writes, a whole model then gives
 * the interpreter's integers. */
#define FNN_ROUND_TFLITE 3

#ifndef FNN_ROUNDING
/** The rounding mode this build uses. */
#define FNN_ROUNDING FNN_ROUND_UP
#endif

/** @cond */
#ifdef __cplusplus
extern "C" {
#endif

#if FNN_ROUNDING == FNN_ROUND_TFLITE
#define FNN_ROUNDING_SYMBOL fnn_built_with_round_tflite
#elif FNN_ROUNDING == FNN_ROUND_GEMMLOWP
#define FNN_ROUNDING_SYMBOL fnn_built_with_round_gemmlowp
#elif FNN_ROUNDING == FNN_ROUND_AWAY
#define FNN_ROUNDING_SYMBOL fnn_built_with_round_away
#else
#define FNN_ROUNDING_SYMBOL fnn_built_with_round_up
#endif
extern const uint8_t FNN_ROUNDING_SYMBOL;

#ifdef __cplusplus
}
#endif
/** @endcond */

/** Fail the link when this file and the library were built with different
 * `FNN_ROUNDING` modes. Converted models call it. */
static inline void fnn_check_rounding(void) {
  /* Without volatile, the compiler drops the reference. */
  (void)*(const volatile uint8_t *)&FNN_ROUNDING_SYMBOL;
}
/** @} */

/** @name Status codes
 * @{ */
/** What the setup and check functions return. Kernels cannot fail and return
 * void. */
typedef enum {
  FNN_OK = 0,    /**< done */
  FNN_ERR_SHAPE, /**< a size or shape out of range */
  FNN_ERR_RANGE, /**< a value out of range */
  FNN_ERR_QUANT, /**< a scale or multiplier flexnn cannot represent */
} FNN_Status;
/** @} */

/** @name Quantisation and shapes
 * @{ */
/** A layer's output multipliers, one for the whole tensor or one per
 * channel. Channel c is scaled by $mult_c 2^{-32 - rsh_c}$. */
typedef struct {
  const int32_t *mult; /**< $[0, 2^{31})$, from fnn_quant_from_scale() */
  const int8_t *rsh;   /**< $[-31, 30]$, from fnn_quant_from_scale() */
  uint32_t n;          /**< 1, or the channel count */
} FNN_Quant;

/** The output's zero point and clamp. A fused ReLU raises lo to the zero
 * point, and a ReLU6 also lowers hi. */
typedef struct {
  int32_t zp; /**< output zero point, $[-128, 127]$ */
  int32_t lo; /**< smallest output, $[-128, hi]$ */
  int32_t hi; /**< largest output, $[lo, 127]$ */
} FNN_Out;

/** A tensor's height, width and channels, stored height-major (NHWC). */
typedef struct {
  uint32_t h; /**< rows */
  uint32_t w; /**< columns */
  uint32_t c; /**< channels */
} FNN_Shape;
/** @} */

#endif /* FNN_TYPES_H */
