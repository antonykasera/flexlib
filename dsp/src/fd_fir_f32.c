/**
 * @file fd_fir_f32.c
 * @brief Float FIR, on the q31 kernel with block floating point without an FPU
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../../internal/fx_build.h"
#include "fd_bfp.h"
#include "fd_fir_core.h"
#include <math.h>
#include <string.h>

static void movef(float *d, const float *s, uint32_t n) {
  FX_OPAQUE(d);
  for (uint32_t i = 0U; i < n; i++) {
    d[i] = s[i];
  }
}

void fd_fir_reset_f32(FD_FirF32 *f) {
  fd_fir_reset_q31(&f->fir);
  for (uint32_t i = 0U; i < f->fir.len; i++) {
    f->xs[i] = 0.0f;
  }
  f->es = -125;
  f->since = 0U;
  f->poison = 0U;
}

#if FX_FPU_PATH
typedef float __attribute__((may_alias)) Flt;

/* hq holds the coefficients as floats, oldest sample's first. */
void fd_fir_init_f32(FD_FirF32 *f, const float *h, fm_q31 *hq, uint32_t ntaps,
                     float *xs, fm_q31 *state, uint32_t state_len) {
  FX_ASSERT(ntaps >= 1U && state_len >= ntaps);
  for (uint32_t k = 0U; k < ntaps; k++) {
    memcpy(&hq[k], &h[ntaps - 1U - k], sizeof hq[k]);
  }
  f->fir.h = hq;
  f->fir.state = state;
  f->fir.ntaps = ntaps;
  f->fir.len = state_len;
  f->fir.wide = 0U;
  f->xs = xs;
  fd_fir_reset_f32(f);
}

/* Output j is the sum over k of h[k] s[j + k], in the order of k, four
 * outputs and four taps a pass. */
static void taps(const Flt *h, const float *s, float *y, uint32_t t,
                 uint32_t m) {
  uint32_t j = 0U;
  for (; j + 4U <= m; j += 4U) {
    const float *p = s + j;
    float a0 = 0.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float x0 = p[0], x1 = p[1], x2 = p[2];
    uint32_t k = 0U;
    for (; k + 4U <= t; k += 4U) {
      float c0 = h[k], c1 = h[k + 1U], c2 = h[k + 2U], c3 = h[k + 3U];
      float x3 = p[k + 3U], x4 = p[k + 4U], x5 = p[k + 5U], x6 = p[k + 6U];
      a0 = fx_fmaf(c0, x0, a0);
      a1 = fx_fmaf(c0, x1, a1);
      a2 = fx_fmaf(c0, x2, a2);
      a3 = fx_fmaf(c0, x3, a3);
      a0 = fx_fmaf(c1, x1, a0);
      a1 = fx_fmaf(c1, x2, a1);
      a2 = fx_fmaf(c1, x3, a2);
      a3 = fx_fmaf(c1, x4, a3);
      a0 = fx_fmaf(c2, x2, a0);
      a1 = fx_fmaf(c2, x3, a1);
      a2 = fx_fmaf(c2, x4, a2);
      a3 = fx_fmaf(c2, x5, a3);
      a0 = fx_fmaf(c3, x3, a0);
      a1 = fx_fmaf(c3, x4, a1);
      a2 = fx_fmaf(c3, x5, a2);
      a3 = fx_fmaf(c3, x6, a3);
      x0 = x4;
      x1 = x5;
      x2 = x6;
    }
    for (; k < t; k++) {
      float c = h[k], x3 = p[k + 3U];
      a0 = fx_fmaf(c, x0, a0);
      a1 = fx_fmaf(c, x1, a1);
      a2 = fx_fmaf(c, x2, a2);
      a3 = fx_fmaf(c, x3, a3);
      x0 = x1;
      x1 = x2;
      x2 = x3;
    }
    y[j] = a0;
    y[j + 1U] = a1;
    y[j + 2U] = a2;
    y[j + 3U] = a3;
  }
  for (; j < m; j++) {
    float a = 0.0f;
    for (uint32_t k = 0U; k < t; k++) {
      a = fx_fmaf(h[k], s[j + k], a);
    }
    y[j] = a;
  }
}

void fd_fir_f32(FD_FirF32 *f, const float *x, float *y, uint32_t n) {
  FD_FirQ31 *q = &f->fir;
  const uint32_t t = q->ntaps;
  while (n != 0U) {
    if (q->w == q->len) {
      movef(f->xs, f->xs + q->w - (t - 1U), t - 1U);
      q->w = t - 1U;
    }
    uint32_t m = q->len - q->w < n ? q->len - q->w : n;
    movef(f->xs + q->w, x, m);
    taps((const Flt *)(const void *)q->h, f->xs + q->w - (t - 1U), y, t, m);
    q->w += m;
    x += m;
    y += m;
    n -= m;
  }
}
#else
/* the smallest e with sum |hq| < 2: the narrow kernel */
void fd_fir_init_f32(FD_FirF32 *f, const float *h, fm_q31 *hq, uint32_t ntaps,
                     float *xs, fm_q31 *state, uint32_t state_len) {
  int32_t e = fd_bfp_exp(h, ntaps);
  FX_ASSERT(e != FD_BFP_BAD);
  for (;;) {
    fd_bfp_to_q31(h, hq, ntaps, e);
    if (fd_fir_gain_q31(hq, ntaps) < (2 << 16)) {
      break;
    }
    e++;
  }
  f->eh = e;
  f->xs = xs;
  fd_fir_init_q31(&f->fir, hq, ntaps, state, state_len);
  fd_fir_reset_f32(f);
}

/* E falls only after th quiet inputs; the history is reconverted from xs */
static void set_exp(FD_FirF32 *f, uint32_t w, uint32_t th, int32_t ec,
                    uint32_t m) {
  int32_t e = f->es;
  if (ec >= e) {
    e = ec;
    f->since = 0U;
  } else if (f->since >= th) {
    int32_t eh = fd_bfp_exp(f->xs + w - th, th);
    e = eh > ec ? eh : ec;
    f->since = 0U;
  } else {
    f->since += m;
  }
  if (e != f->es) {
    f->es = e;
    fd_bfp_to_q31(f->xs + w - th, f->fir.state + w - th, th, e);
  }
}

static void fir_run(FD_FirF32 *f, const float *x, float *y, uint32_t m,
                    int32_t ec) {
  FD_FirQ31 *q = &f->fir;
  const uint32_t t = q->ntaps;
  movef(f->xs + q->w, x, m);
  set_exp(f, q->w, t - 1U, ec, m);
  fd_bfp_to_q31(f->xs + q->w, q->state + q->w, m, f->es);
  k31(q->h, 1U, false, t, q->state + q->w - (t - 1U), NULL, 1U, m, 0U, 0U, 0U,
      NULL, 0, y, f->es + f->eh - 62);
  q->w += m;
}

/* bits: no soft-float compare */
static FX_COLD uint32_t first_bad(const float *x, uint32_t m) {
  uint32_t i = 0U;
  for (; i < m; i++) {
    uint32_t b;
    memcpy(&b, &x[i], sizeof b);
    if ((b & 0x7F800000U) == 0x7F800000U) {
      break;
    }
  }
  return i;
}

static FX_COLD uint32_t spoil(float *y, uint32_t m, uint32_t p) {
  uint32_t k = p < m ? p : m;
  for (uint32_t i = 0U; i < k; i++) {
    y[i] = NAN;
  }
  return p - k;
}

void fd_fir_f32(FD_FirF32 *f, const float *x, float *y, uint32_t n) {
  FD_FirQ31 *q = &f->fir;
  const uint32_t t = q->ntaps;
  while (n != 0U) {
    if (q->w == q->len) {
      move31(q->state, q->state + q->w - (t - 1U), t - 1U);
      movef(f->xs, f->xs + q->w - (t - 1U), t - 1U);
      q->w = t - 1U;
    }
    uint32_t m = q->len - q->w < n ? q->len - q->w : n;
    int32_t ec = fd_bfp_exp(x, m);
    if (FX_UNLIKELY(ec == FD_BFP_BAD)) {
      uint32_t j = first_bad(x, m);
      if (j == 0U) {
        const float zero = 0.0f;
        fir_run(f, &zero, y, 1U, -125);
        f->poison = t;
        m = 1U;
      } else {
        m = j;
        fir_run(f, x, y, m, fd_bfp_exp(x, m));
      }
    } else {
      fir_run(f, x, y, m, ec);
    }
    if (FX_UNLIKELY(f->poison != 0U)) {
      f->poison = spoil(y, m, f->poison);
    }
    x += m;
    y += m;
    n -= m;
  }
}

#endif

float fd_fir_sample_f32(FD_FirF32 *f, float x) {
  float y;
  fd_fir_f32(f, &x, &y, 1U);
  return y;
}
