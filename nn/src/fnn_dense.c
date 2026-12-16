/**
 * @file fnn_dense.c
 * @brief Fully connected layers
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "fnn_dense.h"
#include "../../internal/fx_build.h"
#include "fnn_internal.h"
#include "fnn_quant.h"
#include "fx_arch.h"
#include <stddef.h>
#include <string.h>

#define NOINLINE __attribute__((noinline))

typedef uint32_t __attribute__((may_alias)) Word;

typedef void Rows(const int8_t *x, const int8_t *w, uint32_t n, uint32_t *sum);

#if FX_DSP_PATH
FX_INLINE int32_t word(const int8_t *p) {
  int32_t v;
  memcpy(&v, p, 4U);
  return v;
}

#endif

/* Eight packed rows: one double word of weights per input. */
static NOINLINE void dense_r8(const int8_t *x, const int8_t *w, uint32_t n,
                              uint32_t *sum) {
  const Word *q = (const Word *)(const void *)w;
  uint32_t a[8];
  for (uint32_t j = 0U; j < 8U; j++) {
    a[j] = sum[j];
  }
#pragma GCC unroll 2
  for (uint32_t i = 0U; i < n; i++) {
    int32_t xi = x[i];
    uint32_t v = q[2U * i], u = q[2U * i + 1U];
    a[0] += (uint32_t)(xi * (int8_t)v);
    a[1] += (uint32_t)(xi * (int8_t)(v >> 8));
    a[2] += (uint32_t)(xi * (int8_t)(v >> 16));
    a[3] += (uint32_t)(xi * ((int32_t)v >> 24));
    a[4] += (uint32_t)(xi * (int8_t)u);
    a[5] += (uint32_t)(xi * (int8_t)(u >> 8));
    a[6] += (uint32_t)(xi * (int8_t)(u >> 16));
    a[7] += (uint32_t)(xi * ((int32_t)u >> 24));
  }
  for (uint32_t j = 0U; j < 8U; j++) {
    sum[j] = a[j];
  }
}

/* Four packed rows: one word of weights per input. */
static NOINLINE void dense_r4p(const int8_t *x, const int8_t *w, uint32_t n,
                               uint32_t *sum) {
  const Word *q = (const Word *)(const void *)w;
  uint32_t a0 = sum[0], a1 = sum[1], a2 = sum[2], a3 = sum[3];
  for (uint32_t i = 0U; i < n; i++) {
    int32_t xi = x[i];
    uint32_t v = q[i];
    a0 += (uint32_t)(xi * (int8_t)v);
    a1 += (uint32_t)(xi * (int8_t)(v >> 8));
    a2 += (uint32_t)(xi * (int8_t)(v >> 16));
    a3 += (uint32_t)(xi * ((int32_t)v >> 24));
  }
  sum[0] = a0;
  sum[1] = a1;
  sum[2] = a2;
  sum[3] = a3;
}

#if FX_DSP_PATH && defined(__GNUC__) && !defined(__clang__)
/* The M33 stalls a cycle when an instruction uses an SXTB16, SMLAD or load
 * result at once. GCC's schedulers do not know it and undo the order below. */
#define DSP_ORDER                                                              \
  __attribute__((optimize("no-schedule-insns", "no-schedule-insns2")))
#else
#define DSP_ORDER
#endif

/* Four rows in TFLite's order, each input loaded once for all four. */
static NOINLINE DSP_ORDER void dense_r4(const int8_t *x, const int8_t *w,
                                        uint32_t n, uint32_t *sum) {
  const int8_t *w0 = w, *w1 = w + n, *w2 = w1 + n, *w3 = w2 + n;
  uint32_t a0 = sum[0], a1 = sum[1], a2 = sum[2], a3 = sum[3];
  uint32_t i = 0U;
#if FX_DSP_PATH
  /* Values are computed two instructions before their use. */
  for (const int8_t *p = w, *r = w2, *end = x + (n & ~3U); x != end;) {
    int32_t v = word(x), q0 = word(p), q1 = word(p + n);
    int32_t xe = fx_sxtb16(v), e0 = fx_sxtb16(q0);
    int32_t xo = fx_sxtb16_ror8(v), o0 = fx_sxtb16_ror8(q0);
    a0 = (uint32_t)fx_smlad((int32_t)a0, xe, e0);
    int32_t e1 = fx_sxtb16(q1), q2 = word(r);
    a0 = (uint32_t)fx_smlad((int32_t)a0, xo, o0);
    int32_t o1 = fx_sxtb16_ror8(q1);
    a1 = (uint32_t)fx_smlad((int32_t)a1, xe, e1);
    int32_t q3 = word(r + n);
    a1 = (uint32_t)fx_smlad((int32_t)a1, xo, o1);
    int32_t e2 = fx_sxtb16(q2), o2 = fx_sxtb16_ror8(q2);
    a2 = (uint32_t)fx_smlad((int32_t)a2, xe, e2);
    int32_t e3 = fx_sxtb16(q3);
    a2 = (uint32_t)fx_smlad((int32_t)a2, xo, o2);
    int32_t o3 = fx_sxtb16_ror8(q3);
    a3 = (uint32_t)fx_smlad((int32_t)a3, xe, e3);
    x += 4;
    p += 4;
    r += 4;
    a3 = (uint32_t)fx_smlad((int32_t)a3, xo, o3);
  }
  i = n & ~3U;
  x -= i;
#endif
  for (; i < n; i++) {
    int32_t xi = x[i];
    a0 += (uint32_t)(xi * w0[i]);
    a1 += (uint32_t)(xi * w1[i]);
    a2 += (uint32_t)(xi * w2[i]);
    a3 += (uint32_t)(xi * w3[i]);
  }
  sum[0] = a0;
  sum[1] = a1;
  sum[2] = a2;
  sum[3] = a3;
}

static void dense_r1(const int8_t *x, const int8_t *w, uint32_t n,
                     uint32_t *sum) {
  uint32_t a = *sum;
  for (uint32_t i = 0U; i < n; i++) {
    a += (uint32_t)(x[i] * w[i]);
  }
  *sum = a;
}

#if FX_DSP_PATH
typedef struct {
  int32_t a0, a1, c0, c1;
} Sum2x2;

FX_INLINE int32_t word_ia(const int8_t **p) {
  int32_t v = word(*p);
  *p += 4;
  return v;
}

/* Four columns of two rows for inputs *x and *x + du, which share the weight
 * words. Values are computed two instructions before their use. */
FX_INLINE void step2x2(Sum2x2 *s, const int8_t **x, ptrdiff_t du,
                       const int8_t **p, uint32_t n) {
  int32_t q0 = word_ia(p);
  int32_t e0 = fx_sxtb16(q0);
  int32_t v = word_ia(x);
  int32_t ve = fx_sxtb16(v);
  int32_t q1 = word(*p + n - 4);
  int32_t o0 = fx_sxtb16_ror8(q0);
  int32_t vo = fx_sxtb16_ror8(v);
  s->a0 = fx_smlad(s->a0, ve, e0);
  int32_t e1 = fx_sxtb16(q1), o1 = fx_sxtb16_ror8(q1);
  s->a0 = fx_smlad(s->a0, vo, o0);
  s->a1 = fx_smlad(s->a1, ve, e1);
  v = word(*x + du - 4);
  s->a1 = fx_smlad(s->a1, vo, o1);
  ve = fx_sxtb16(v);
  vo = fx_sxtb16_ror8(v);
  s->c0 = fx_smlad(s->c0, ve, e0);
  s->c1 = fx_smlad(s->c1, ve, e1);
  s->c0 = fx_smlad(s->c0, vo, o0);
  s->c1 = fx_smlad(s->c1, vo, o1);
}

static NOINLINE void dense_r2x2_tail(const int8_t *x, const int8_t *u,
                                     const int8_t *w, uint32_t n, uint32_t i,
                                     uint32_t *sum) {
  const int8_t *w1 = w + n;
  for (; i < n; i++) {
    sum[0] += (uint32_t)(x[i] * w[i]);
    sum[1] += (uint32_t)(x[i] * w1[i]);
    sum[2] += (uint32_t)(u[i] * w[i]);
    sum[3] += (uint32_t)(u[i] * w1[i]);
  }
}

/* Two rows for inputs x and u, which share the weight words. */
static NOINLINE DSP_ORDER void dense_r2x2(const int8_t *x, const int8_t *u,
                                          const int8_t *w, uint32_t n,
                                          uint32_t *sum) {
  const int8_t *p = w;
  const ptrdiff_t du = u - x;
  Sum2x2 s = {(int32_t)sum[0], (int32_t)sum[1], (int32_t)sum[2],
              (int32_t)sum[3]};
  for (const int8_t *end = x + (n & ~15U); x != end;) {
    step2x2(&s, &x, du, &p, n);
    step2x2(&s, &x, du, &p, n);
    step2x2(&s, &x, du, &p, n);
    step2x2(&s, &x, du, &p, n);
  }
  for (const int8_t *end = x + (n & 12U); x != end;) {
    step2x2(&s, &x, du, &p, n);
  }
  sum[0] = (uint32_t)s.a0;
  sum[1] = (uint32_t)s.a1;
  sum[2] = (uint32_t)s.c0;
  sum[3] = (uint32_t)s.c1;
  if ((n & 3U) != 0U) {
    uint32_t i = n & ~3U;
    dense_r2x2_tail(x - i, x - i + du, p - i, n, i, sum);
  }
}
#endif

FX_INLINE void dense(const FNN_Dense *l, const int8_t *x, int8_t *y, int mode) {
  const int8_t *w = l->w;
  const int32_t *b = l->b;
  const int32_t *mult = l->q.mult;
  const int8_t *rsh = l->q.rsh;
  uint32_t n = l->n_in, m = l->n_out, step = l->q.n == 1U ? 0U : 1U;
  uint32_t packed = l->packed;
  int32_t zp = l->o.zp, lo = l->o.lo, hi = l->o.hi;
  FX_ASSERT(l->q.n == 1U || l->q.n == m);
  FX_ASSERT(packed <= 1U && (!packed || ((uintptr_t)w & 3U) == 0U));
  FX_ASSERT(x != y);
  for (uint32_t o = 0U; o < m;) {
    uint32_t rows = m - o >= 8U && packed ? 8U : (m - o >= 4U ? 4U : 1U);
    Rows *k = rows == 8U   ? dense_r8
              : rows == 4U ? (packed ? dense_r4p : dense_r4)
                           : dense_r1;
    uint32_t sum[8];
    for (uint32_t j = 0U; j < rows; j++) {
      sum[j] = b != NULL ? (uint32_t)b[o + j] : 0U;
    }
    k(x, w + o * n, n, sum);
    for (uint32_t j = 0U; j < rows; j++) {
      uint32_t c = (o + j) * step;
      int32_t v = fnn_requant_as((int32_t)sum[j], mult[c], rsh[c], mode);
      y[o + j] = fnn_clamp_s8(v, zp, lo, hi);
    }
    o += rows;
  }
}

void fnn_dense_s8(const FNN_Dense *l, const int8_t *x, int8_t *y) {
  dense(l, x, y, FNN_RULE_FC);
}

#if FNN_RULE_FC != FNN_RULE
void fnn_dense_conv_s8(const FNN_Dense *l, const int8_t *x, int8_t *y) {
  dense(l, x, y, FNN_RULE);
}
#endif

#if FX_DSP_PATH
/* Pairs of rows for at most 16 inputs, in multiples of 4. A call per pair
 * would cost more than its sums. */
static NOINLINE void dense2_small(const FNN_Dense *l, const int8_t *x,
                                  const int8_t *u, int8_t *y) {
  const int8_t *w = l->w;
  const int32_t *b = l->b;
  uint32_t n = l->n_in, m = l->n_out, step = l->q.n == 1U ? 0U : 1U;
  const ptrdiff_t du = u - x;
  const int32_t *mult = l->q.mult;
  const int8_t *rsh = l->q.rsh;
  const int32_t zp = l->o.zp, lo = l->o.lo, hi = l->o.hi;
  for (uint32_t o = 0U; o + 1U < m; o += 2U) {
    int32_t b0 = b != NULL ? b[o] : 0, b1 = b != NULL ? b[o + 1U] : 0;
    Sum2x2 s = {b0, b1, b0, b1};
    const int8_t *xp = x, *p = w + o * n;
    for (const int8_t *end = x + n; xp != end;) {
      step2x2(&s, &xp, du, &p, n);
    }
    const uint32_t c0 = o * step, c1 = (o + 1U) * step;
    const int32_t m0 = mult[c0], m1 = mult[c1], r0 = rsh[c0], r1 = rsh[c1];
    y[o] = fnn_clamp_s8(fnn_requant_as(s.a0, m0, r0, FNN_RULE), zp, lo, hi);
    y[o + 1U] =
        fnn_clamp_s8(fnn_requant_as(s.a1, m1, r1, FNN_RULE), zp, lo, hi);
    y[m + o] = fnn_clamp_s8(fnn_requant_as(s.c0, m0, r0, FNN_RULE), zp, lo, hi);
    y[m + o + 1U] =
        fnn_clamp_s8(fnn_requant_as(s.c1, m1, r1, FNN_RULE), zp, lo, hi);
  }
}

void fnn_dense2_conv_s8(const FNN_Dense *l, const int8_t *x, const int8_t *u,
                        int8_t *y) {
  const int8_t *w = l->w;
  const int32_t *b = l->b;
  uint32_t n = l->n_in, m = l->n_out, step = l->q.n == 1U ? 0U : 1U;
  uint32_t o = 0U;
  FX_ASSERT(l->packed == 0U && (l->q.n == 1U || l->q.n == m));
  if (n <= 16U && (n & 3U) == 0U) {
    dense2_small(l, x, u, y);
    o = m & ~1U;
  }
  for (; o < m;) {
    uint32_t rows = m - o >= 2U ? 2U : 1U;
    uint32_t sum[4];
    for (uint32_t j = 0U; j < rows; j++) {
      sum[j] = sum[2U + j] = b != NULL ? (uint32_t)b[o + j] : 0U;
    }
    if (rows == 2U) {
      dense_r2x2(x, u, w + o * n, n, sum);
    } else {
      dense_r1(x, w + o * n, n, &sum[0]);
      dense_r1(u, w + o * n, n, &sum[2]);
    }
    for (uint32_t j = 0U; j < rows; j++) {
      uint32_t c = (o + j) * step;
      int32_t v = fnn_requant_as((int32_t)sum[j], l->q.mult[c], l->q.rsh[c],
                                 FNN_RULE);
      int32_t t = fnn_requant_as((int32_t)sum[2U + j], l->q.mult[c],
                                 l->q.rsh[c], FNN_RULE);
      y[o + j] = fnn_clamp_s8(v, l->o.zp, l->o.lo, l->o.hi);
      y[m + o + j] = fnn_clamp_s8(t, l->o.zp, l->o.lo, l->o.hi);
    }
    o += rows;
  }
}
#endif

static void interleave(const int8_t *w, uint32_t n, uint32_t rows, int8_t *p) {
  for (uint32_t i = 0U; i < n; i++) {
    for (uint32_t j = 0U; j < rows; j++) {
      p[i * rows + j] = w[j * n + i];
    }
  }
}

void fnn_dense_pack_s8(const int8_t *w, uint32_t n_in, uint32_t n_out,
                       int8_t *packed) {
  uint32_t o = 0U;
  for (; n_out - o >= 8U; o += 8U) {
    interleave(w + o * n_in, n_in, 8U, packed + o * n_in);
  }
  if (n_out - o >= 4U) {
    interleave(w + o * n_in, n_in, 4U, packed + o * n_in);
    o += 4U;
  }
  memcpy(packed + o * n_in, w + o * n_in, (n_out - o) * n_in);
}

void fnn_fold_bias_s8(const int8_t *w, uint32_t n_in, uint32_t n_out,
                      const int32_t *b, int32_t zx, int32_t *b_out) {
  for (uint32_t o = 0U; o < n_out; o++) {
    int32_t s = 0;
    for (uint32_t i = 0U; i < n_in; i++) {
      s += w[o * n_in + i];
    }
    uint32_t v = (b != NULL ? (uint32_t)b[o] : 0U) - (uint32_t)zx * (uint32_t)s;
    b_out[o] = (int32_t)v;
  }
}
