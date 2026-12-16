/**
 * @file fd_stats.c
 * @brief Block statistics from exact sums
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../../internal/fx_build.h"
#include "fd_vec.h"
#include "fd_wide.h"
#include "fm_sqrt.h"
#include <stddef.h>
#include <string.h>

/* ---- exact sums ---- */

#if FX_DSP_PATH
FX_INLINE int32_t ld2(const fm_q15 *p) {
  int32_t v;
  memcpy(&v, p, 4U);
  return v;
}

/* SMLALD against (1, 1) adds a pair. */
int64_t fd_sum_q15(const fm_q15 *x, uint32_t n) {
  const int32_t one = 0x00010001;
  int64_t s = 0;
  for (uint32_t k = n >> 3; k != 0U; k--) {
    int32_t x0 = ld2(x), x1 = ld2(x + 2), x2 = ld2(x + 4), x3 = ld2(x + 6);
    s = fx_smlald(s, x0, one);
    s = fx_smlald(s, x1, one);
    s = fx_smlald(s, x2, one);
    s = fx_smlald(s, x3, one);
    x += 8;
  }
  for (uint32_t k = (n >> 1) & 3U; k != 0U; k--) {
    s = fx_smlald(s, ld2(x), one);
    x += 2;
  }
  return (n & 1U) != 0U ? s + *x : s;
}
#else
int64_t fd_sum_q15(const fm_q15 *x, uint32_t n) {
  int64_t s = 0;
  while (n > 0U) {
    uint32_t m = n < 65536U ? n : 65536U; /* |sum| <= 2^31 in int32 */
    int32_t t = 0;
    FX_UNROLL(4)
    for (uint32_t i = 0U; i < m; i++) {
      t += x[i];
    }
    s += t;
    x += m;
    n -= m;
  }
  return s;
}
#endif

/* v ^ (v << 1) has its top bit at the first bit below the sign run */
uint32_t fd_headroom_q15(const fm_q15 *x, uint32_t n) {
  uint32_t acc = 0U;
  FX_UNROLL(4)
  for (uint32_t i = 0U; i < n; i++) {
    uint32_t v = (uint32_t)(int32_t)x[i];
    acc |= v ^ (v << 1);
  }
  return 15U - (31U - fx_clz(acc | 1U));
}

uint32_t fd_headroom_q31(const fm_q31 *x, uint32_t n) {
  uint32_t acc = 0U;
  FX_UNROLL(4)
  for (uint32_t i = 0U; i < n; i++) {
    uint32_t v = (uint32_t)x[i];
    acc |= v ^ (v << 1);
  }
  return fx_clz(acc | 1U);
}

int64_t fd_sum_q31(const fm_q31 *x, uint32_t n) {
  int64_t s = 0;
  FX_UNROLL(4)
  for (uint32_t i = 0U; i < n; i++) {
    s += x[i];
  }
  return s;
}

/* round(s / n), ties up */
static int64_t div_round(int64_t s, uint32_t n) {
  if (s >= INT32_MIN && s <= INT32_MAX && n <= (uint32_t)INT32_MAX) {
    int32_t q = (int32_t)s / (int32_t)n;
    int32_t r = (int32_t)s - q * (int32_t)n;
    if (r < 0) {
      r += (int32_t)n;
      q--;
    }
    return q + (2U * (uint32_t)r >= n ? 1 : 0);
  }
  int64_t q = s / (int64_t)n;
  int64_t r = s % (int64_t)n;
  if (r < 0) {
    r += n;
    q--;
  }
  return q + (2 * r >= (int64_t)n ? 1 : 0);
}

fm_q15 fd_mean_q15(const fm_q15 *x, uint32_t n) {
  FX_ASSERT(n >= 1U);
  return (fm_q15)div_round(fd_sum_q15(x, n), n);
}

fm_q31 fd_mean_q31(const fm_q31 *x, uint32_t n) {
  FX_ASSERT(n >= 1U);
  return (fm_q31)div_round(fd_sum_q31(x, n), n);
}

#if FX_DSP_PATH
int64_t fd_dot_q15(const fm_q15 *a, const fm_q15 *b, uint32_t n) {
  int64_t s = 0;
  for (uint32_t k = n >> 3; k != 0U; k--) {
    int32_t a0 = ld2(a), a1 = ld2(a + 2), a2 = ld2(a + 4), a3 = ld2(a + 6);
    int32_t b0 = ld2(b), b1 = ld2(b + 2), b2 = ld2(b + 4), b3 = ld2(b + 6);
    s = fx_smlald(s, a0, b0);
    s = fx_smlald(s, a1, b1);
    s = fx_smlald(s, a2, b2);
    s = fx_smlald(s, a3, b3);
    a += 8;
    b += 8;
  }
  for (uint32_t k = (n >> 1) & 3U; k != 0U; k--) {
    s = fx_smlald(s, ld2(a), ld2(b));
    a += 2;
    b += 2;
  }
  return (n & 1U) != 0U ? s + *a * *b : s;
}

uint64_t fd_power_q15(const fm_q15 *x, uint32_t n) {
  int64_t s = 0;
  for (uint32_t k = n >> 3; k != 0U; k--) {
    int32_t x0 = ld2(x), x1 = ld2(x + 2), x2 = ld2(x + 4), x3 = ld2(x + 6);
    s = fx_smlald(s, x0, x0);
    s = fx_smlald(s, x1, x1);
    s = fx_smlald(s, x2, x2);
    s = fx_smlald(s, x3, x3);
    x += 8;
  }
  for (uint32_t k = (n >> 1) & 3U; k != 0U; k--) {
    int32_t v = ld2(x);
    s = fx_smlald(s, v, v);
    x += 2;
  }
  return (uint64_t)((n & 1U) != 0U ? s + *x * *x : s);
}
#else
int64_t fd_dot_q15(const fm_q15 *a, const fm_q15 *b, uint32_t n) {
  int64_t s = 0;
  FX_UNROLL(4)
  for (uint32_t i = 0U; i < n; i++) {
    s += a[i] * b[i];
  }
  return s;
}

uint64_t fd_power_q15(const fm_q15 *x, uint32_t n) {
  uint64_t s = 0U;
  FX_UNROLL(4)
  for (uint32_t i = 0U; i < n; i++) {
    s += (uint32_t)(x[i] * x[i]);
  }
  return s;
}
#endif

int64_t fd_dot_q31(const fm_q31 *a, const fm_q31 *b, uint32_t n) {
  return sum96_q48(sum96_dot(a, b, n));
}

/* Two squares fit 64 bits. The low and high words of these pair sums add up in
 * separate 64-bit totals, which cannot overflow. */
static FD_U128 power96_q31(const fm_q31 *x, uint32_t n) {
  uint64_t lo = 0U, hi = 0U;
  for (uint32_t k = n >> 2; k != 0U; k--) {
    int64_t t = (int64_t)x[0] * x[0], u = (int64_t)x[2] * x[2];
    uint64_t a = (uint64_t)t + (uint64_t)((int64_t)x[1] * x[1]);
    uint64_t b = (uint64_t)u + (uint64_t)((int64_t)x[3] * x[3]);
    lo += (uint32_t)a;
    hi += (uint32_t)(a >> 32);
    lo += (uint32_t)b;
    hi += (uint32_t)(b >> 32);
    x += 4;
  }
  if ((n & 2U) != 0U) {
    uint64_t t =
        (uint64_t)((int64_t)x[0] * x[0]) + (uint64_t)((int64_t)x[1] * x[1]);
    lo += (uint32_t)t;
    hi += (uint32_t)(t >> 32);
    x += 2;
  }
  if ((n & 1U) != 0U) {
    uint64_t t = (uint64_t)((int64_t)x[0] * x[0]);
    lo += (uint32_t)t;
    hi += (uint32_t)(t >> 32);
  }
  return fd_u128_add(fd_u128(0U, lo), fd_u128_shl(fd_u128(0U, hi), 32U));
}

uint64_t fd_power_q31(const fm_q31 *x, uint32_t n) {
  FD_U128 s = fd_u128_add(power96_q31(x, n), fd_u128(0U, 8192U));
  if (s.hi >= 16384U) {
    return UINT64_MAX;
  }
  return (s.hi << 50) | (s.lo >> 14);
}

/* ---- rms, var, std: correctly rounded from the exact sums ---- */

/* round(sqrt(num / (d1 d2))); the quotient fits 64 bits */
static uint32_t sqrt_round(FD_U128 num, uint32_t d1, uint32_t d2) {
  FD_U128 v = num;
  (void)fd_u128_divmod32(&v, d1);
  (void)fd_u128_divmod32(&v, d2);
  uint32_t r = fm_isqrt64(v.lo);
  uint64_t t = 2U * (uint64_t)r + 1U;
  FD_U128 up = fd_u128_mul32(fd_u128_mul32(fd_u128_mul64(t, t), d1), d2);
  return fd_u128_ge(fd_u128_shl(num, 2U), up) ? r + 1U : r;
}

/* round(sqrt(num / d)) for num < 2^61 and num / d < 2^32 */
static uint32_t sqrt_round64(uint64_t num, uint32_t d) {
  uint32_t rem;
  uint32_t v = fd_divlu((uint32_t)(num >> 32), (uint32_t)num, d, &rem);
  uint32_t r = fm_isqrt32(v);
  uint64_t t = 2U * (uint64_t)r + 1U;
  return 4U * num >= t * t * d ? r + 1U : r;
}

/* round(sqrt(num / n)) for num <= n 2^62. With num = v n + rem and
 * D = 4v - (2r + 1)^2, rounding up needs D >= 0, or D = -1 and 4 rem >= n. */
static uint32_t rms_round96(FD_U128 num, uint32_t n) {
  uint32_t rem;
  uint32_t q1 = fd_divlu((uint32_t)num.hi, (uint32_t)(num.lo >> 32), n, &rem);
  uint32_t q0 = fd_divlu(rem, (uint32_t)num.lo, n, &rem);
  uint64_t v = ((uint64_t)q1 << 32) | q0;
  uint32_t r = fm_isqrt64(v);
  uint64_t t = 2U * (uint64_t)r + 1U;
  uint64_t d = 4U * v - t * t;
  return (int64_t)d >= 0 || (d == UINT64_MAX && 4U * (uint64_t)rem >= n)
             ? r + 1U
             : r;
}

/* n sum x^2 - (sum x)^2 for q15 values, below 2^60 when n <= 2^15 */
static uint64_t var_num64(const fm_q15 *x, uint32_t n) {
  int64_t s1 = fd_sum_q15(x, n);
  uint64_t m = s1 < 0 ? 0U - (uint64_t)s1 : (uint64_t)s1;
  return n * fd_power_q15(x, n) - m * m;
}

/* n sum x^2 - (sum x)^2 */
static FD_U128 var_num(int64_t s1, FD_U128 s2, uint32_t n) {
  uint64_t m = s1 < 0 ? 0U - (uint64_t)s1 : (uint64_t)s1;
  return fd_u128_sub(fd_u128_mul32(s2, n), fd_u128_mul64(m, m));
}

/* round(num / (n (n - 1) 2^f)), saturated to 2^(sat) - 1 */
static uint32_t var_round(FD_U128 num, uint32_t n, uint32_t f, uint32_t sat) {
  uint64_t d = (uint64_t)n * (n - 1U);
  FD_U128 q = fd_u128_add(fd_u128_shl(num, 1U), fd_u128_shl(fd_u128(0U, d), f));
  (void)fd_u128_divmod32(&q, n);
  (void)fd_u128_divmod32(&q, n - 1U);
  q = fd_u128_shr(q, f + 1U);
  uint32_t max = (uint32_t)((1ULL << sat) - 1U);
  return q.lo > max ? max : (uint32_t)q.lo;
}

static void moments_q15(const fm_q15 *x, uint32_t n, int64_t *s1, FD_U128 *s2) {
  *s1 = fd_sum_q15(x, n);
  *s2 = fd_u128(0U, fd_power_q15(x, n));
}

static void moments_q31(const fm_q31 *x, uint32_t n, int64_t *s1, FD_U128 *s2) {
  *s1 = fd_sum_q31(x, n);
  *s2 = power96_q31(x, n);
}

fm_q15 fd_rms_q15(const fm_q15 *x, uint32_t n) {
  FX_ASSERT(n >= 1U);
  uint64_t s2 = fd_power_q15(x, n);
  uint32_t r = s2 < (1ULL << 61) ? sqrt_round64(s2, n)
                                 : sqrt_round(fd_u128(0U, s2), n, 1U);
  return (fm_q15)(r > 32767U ? 32767U : r);
}

fm_q31 fd_rms_q31(const fm_q31 *x, uint32_t n) {
  FX_ASSERT(n >= 1U);
  uint32_t r = rms_round96(power96_q31(x, n), n);
  return (fm_q31)(r > (uint32_t)INT32_MAX ? (uint32_t)INT32_MAX : r);
}

fm_q15 fd_var_q15(const fm_q15 *x, uint32_t n) {
  FX_ASSERT(n >= 2U && n < (1UL << 24));
  if (n <= 32768U) {
    /* round(num / (d 2^15)) = (floor(2 num / d) + 2^15) >> 16 */
    uint64_t num2 = var_num64(x, n) << 1;
    uint32_t rem;
    uint64_t q =
        fd_divlu((uint32_t)(num2 >> 32), (uint32_t)num2, n * (n - 1U), &rem);
    q = (q + 32768U) >> 16;
    return (fm_q15)(q > 32767U ? 32767U : q);
  }
  int64_t s1;
  FD_U128 s2;
  moments_q15(x, n, &s1, &s2);
  return (fm_q15)var_round(var_num(s1, s2, n), n, 15U, 15U);
}

fm_q31 fd_var_q31(const fm_q31 *x, uint32_t n) {
  FX_ASSERT(n >= 2U && n < (1UL << 24));
  int64_t s1;
  FD_U128 s2;
  moments_q31(x, n, &s1, &s2);
  return (fm_q31)var_round(var_num(s1, s2, n), n, 31U, 31U);
}

fm_q15 fd_std_q15(const fm_q15 *x, uint32_t n) {
  FX_ASSERT(n >= 2U && n < (1UL << 24));
  if (n <= 32768U) {
    uint32_t r = sqrt_round64(var_num64(x, n), n * (n - 1U));
    return (fm_q15)(r > 32767U ? 32767U : r);
  }
  int64_t s1;
  FD_U128 s2;
  moments_q15(x, n, &s1, &s2);
  uint32_t r = sqrt_round(var_num(s1, s2, n), n, n - 1U);
  return (fm_q15)(r > 32767U ? 32767U : r);
}

fm_q31 fd_std_q31(const fm_q31 *x, uint32_t n) {
  FX_ASSERT(n >= 2U && n < (1UL << 24));
  int64_t s1;
  FD_U128 s2;
  moments_q31(x, n, &s1, &s2);
  uint32_t r = sqrt_round(var_num(s1, s2, n), n, n - 1U);
  return (fm_q31)(r > (uint32_t)INT32_MAX ? (uint32_t)INT32_MAX : r);
}

/* ---- min, max ---- */

#define FD_PICK(v, i, better)                                                  \
  if ((v)better best) {                                                        \
    best = (v);                                                                \
    at = (i);                                                                  \
  }

#define FD_EXTREME(T, x, n, index, better)                                     \
  do {                                                                         \
    FX_ASSERT((n) >= 1U);                                                      \
    T best = (x)[0];                                                           \
    uint32_t at = 0U;                                                          \
    uint32_t i_ = 1U;                                                          \
    for (; i_ + 4U <= (n); i_ += 4U) {                                         \
      T v0 = (x)[i_], v1 = (x)[i_ + 1U], v2 = (x)[i_ + 2U], v3 = (x)[i_ + 3U]; \
      FD_PICK(v0, i_, better)                                                  \
      FD_PICK(v1, i_ + 1U, better)                                             \
      FD_PICK(v2, i_ + 2U, better)                                             \
      FD_PICK(v3, i_ + 3U, better)                                             \
    }                                                                          \
    for (; i_ < (n); i_++) {                                                   \
      FD_PICK((x)[i_], i_, better)                                             \
    }                                                                          \
    if ((index) != NULL) {                                                     \
      *(index) = at;                                                           \
    }                                                                          \
    return best;                                                               \
  } while (0)

fm_q15 fd_min_q15(const fm_q15 *x, uint32_t n, uint32_t *index) {
  FD_EXTREME(fm_q15, x, n, index, <);
}

fm_q31 fd_min_q31(const fm_q31 *x, uint32_t n, uint32_t *index) {
  FD_EXTREME(fm_q31, x, n, index, <);
}

fm_q15 fd_max_q15(const fm_q15 *x, uint32_t n, uint32_t *index) {
  FD_EXTREME(fm_q15, x, n, index, >);
}

fm_q31 fd_max_q31(const fm_q31 *x, uint32_t n, uint32_t *index) {
  FD_EXTREME(fm_q31, x, n, index, >);
}

FX_INLINE uint32_t mag32(int32_t v) {
  return v < 0 ? 0U - (uint32_t)v : (uint32_t)v;
}

fm_q15 fd_absmax_q15(const fm_q15 *x, uint32_t n, uint32_t *index) {
  FX_ASSERT(n >= 1U);
  uint32_t best = mag32(x[0]);
  uint32_t at = 0U;
  for (uint32_t i = 1U; i < n; i++) {
    uint32_t m = mag32(x[i]);
    if (m > best) {
      best = m;
      at = i;
    }
  }
  if (index != NULL) {
    *index = at;
  }
  return (fm_q15)(best > 32767U ? 32767U : best);
}

fm_q31 fd_absmax_q31(const fm_q31 *x, uint32_t n, uint32_t *index) {
  FX_ASSERT(n >= 1U);
  uint32_t best = mag32(x[0]);
  uint32_t at = 0U;
  for (uint32_t i = 1U; i < n; i++) {
    uint32_t m = mag32(x[i]);
    if (m > best) {
      best = m;
      at = i;
    }
  }
  if (index != NULL) {
    *index = at;
  }
  return (fm_q31)(best > (uint32_t)INT32_MAX ? (uint32_t)INT32_MAX : best);
}

void fd_minmax_q15(const fm_q15 *x, uint32_t n, fm_q15 *min, fm_q15 *max) {
  FX_ASSERT(n >= 1U);
  fm_q15 lo = x[0], hi = x[0];
  for (uint32_t i = 1U; i < n; i++) {
    lo = x[i] < lo ? x[i] : lo;
    hi = x[i] > hi ? x[i] : hi;
  }
  *min = lo;
  *max = hi;
}

void fd_minmax_q31(const fm_q31 *x, uint32_t n, fm_q31 *min, fm_q31 *max) {
  FX_ASSERT(n >= 1U);
  fm_q31 lo = x[0], hi = x[0];
  for (uint32_t i = 1U; i < n; i++) {
    lo = x[i] < lo ? x[i] : lo;
    hi = x[i] > hi ? x[i] : hi;
  }
  *min = lo;
  *max = hi;
}
