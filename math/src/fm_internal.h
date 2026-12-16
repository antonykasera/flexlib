/**
 * @file fm_internal.h
 * @brief Helpers shared by flexmath sources (not part of the API)
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FM_INTERNAL_H
#define FM_INTERNAL_H

#include "../../internal/fm_sum.h"
#include "fm_tables.h"
#include "fu_bits.h"
#include "fx_arch.h"
#include <stdint.h>

FX_INLINE uint32_t mag(int32_t x) {
  return x < 0 ? 0U - (uint32_t)x : (uint32_t)x;
}

/* floor(sqrt(x)) for x in [2^30, 2^32): table seed, one Newton step */
FX_INLINE uint32_t sqrt_norm32(uint32_t x) {
  uint32_t s = fm_sqrt_seed[(x >> 25) - 32U];
  s = (s + x / s) >> 1;
  s -= s >> 16; /* 65536 -> 65535, so s * s can't wrap */
  return s * s > x ? s - 1U : s;
}

/* floor(sqrt(x)) for x in [2^62, 2^64) */
FX_INLINE uint32_t sqrt_norm64(uint64_t x) {
  uint32_t h = sqrt_norm32((uint32_t)(x >> 32));
  uint64_t d = x - ((uint64_t)(h * h) << 32);
  uint64_t s = ((uint64_t)h << 16) + (uint32_t)(d >> 17) / h;
  uint32_t r = s > 0xFFFFFFFFU ? 0xFFFFFFFFU : (uint32_t)s;
  return (uint64_t)r * r > x ? r - 1U : r;
}

#define LN2_Q32 2977044472U

/* 2^(k / 64 + r) in Q38, r = r38 2^-38 < 2^-6 */
FX_INLINE uint64_t exp2_q38(uint32_t k, uint32_t r38) {
  uint32_t a = fx_umull_hi(r38, LN2_Q32);
  uint32_t a2 = fx_umull_hi(a, a); /* a^2, Q44 */
  uint32_t a3 = (((a2 >> 16) * (a >> 16)) >> 12) * 10923U >> 16;
  uint32_t a4 = (a3 * (a >> 16)) >> 24;
  uint32_t q = a + (a2 >> 7) + a3 + a4;
  uint32_t t = fm_exp2_tab[k];
  return (1ULL << 38) + ((uint64_t)t << 6) + fm_exp2_lo[k] + q +
         fx_umull_hi(t, q);
}

/* floor(m 2^16 / d) and remainder, d >= 2^31, m < d 2^16 (divlu) */
FX_INLINE uint32_t udiv_norm(uint64_t m, uint32_t d, uint32_t *rem) {
  uint32_t nh = (uint32_t)(m >> 16);
  uint32_t n1 = (uint32_t)m & 0xFFFFU;
  uint32_t d1 = d >> 16;
  uint32_t d0 = d & 0xFFFFU;
  uint32_t q1 = nh / d1;
  uint32_t r = nh - q1 * d1;
  while (q1 * d0 > ((r << 16) | n1)) {
    q1--;
    r += d1;
    if (r > 0xFFFFU) {
      break;
    }
  }
  uint32_t u = ((nh << 16) | n1) - q1 * d;
  uint32_t q0 = u / d1;
  r = u - q0 * d1;
  while (q0 * d0 > (r << 16)) {
    q0--;
    r += d1;
    if (r > 0xFFFFU) {
      break;
    }
  }
  *rem = (u << 16) - q0 * d;
  return (q1 << 16) | q0;
}

#endif /* FM_INTERNAL_H */
