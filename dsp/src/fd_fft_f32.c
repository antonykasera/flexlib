/**
 * @file fd_fft_f32.c
 * @brief Float FFTs, radix-4 in float on an FPU, else on the q31 transforms
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../../internal/fx_build.h"
#include "fd_bfp.h"
#include "fd_fft_core.h"
#include <math.h>

static FX_COLD void spoil(float *x, uint32_t n) {
  for (uint32_t i = 0U; i < n; i++) {
    x[i] = NAN;
  }
}

#if FX_FPU_PATH
#define QP FD_FFT_QP
#define TAB FD_FFT_TAB

/* a table entry at 2^31 as a float */
FX_INLINE float twf(uint32_t t) { return (float)t * 0x1p-31f; }

/* cos, sin of a / (4 QP) turns, 0 < a < 2 QP */
FX_INLINE void tw(uint32_t a, float *c, float *s) {
  if (a <= QP) {
    *s = twf(TAB[a]);
    *c = twf(TAB[QP - a]);
  } else {
    *s = twf(TAB[2U * QP - a]);
    *c = -twf(TAB[a - QP]);
  }
}

FX_INLINE void swap(float *x, uint32_t a, uint32_t b) {
  float ur = x[2U * a], ui = x[2U * a + 1U];
  x[2U * a] = x[2U * b];
  x[2U * a + 1U] = x[2U * b + 1U];
  x[2U * b] = ur;
  x[2U * b + 1U] = ui;
}

/* bit reversal, n >= 4 */
static void rev(float *x, uint32_t n) {
  const uint32_t h = n >> 1;
  const uint32_t s = fx_clz(n) + 1U;
  for (uint32_t i = 0U; i < h; i += 2U) {
    uint32_t r = fx_rbit(i) >> s;
    swap(x, i + 1U, r + h);
    if (i < r) {
      swap(x, i, r);
      swap(x, i + h + 1U, r + h + 1U);
    }
  }
}

static void flip(float *x, uint32_t n) {
  for (uint32_t a = 1U, b = n - 1U; a < b; a++, b--) {
    swap(x, a, b);
  }
}

/* c stays 0 for a finite v, and becomes NaN once v is inf or NaN */
FX_INLINE float chk(float c, float v) { return fx_fmaf(v, 0.0f, c); }

/* the first stage scales by g when sc; with ck it returns 0 when all inputs
 * are finite, NaN otherwise */
FX_INLINE float t2(float *x, uint32_t n, float g, bool sc, bool ck) {
  float c0 = 0.0f, c1 = 0.0f, c2 = 0.0f, c3 = 0.0f;
  for (uint32_t k = n >> 1; k != 0U; k--) {
    float ar = x[0], ai = x[1], br = x[2], bi = x[3];
    if (ck) {
      c0 = chk(c0, ar);
      c1 = chk(c1, ai);
      c2 = chk(c2, br);
      c3 = chk(c3, bi);
    }
    x[0] = sc ? (ar + br) * g : ar + br;
    x[1] = sc ? (ai + bi) * g : ai + bi;
    x[2] = sc ? (ar - br) * g : ar - br;
    x[3] = sc ? (ai - bi) * g : ai - bi;
    x += 4;
  }
  return (c0 + c1) + (c2 + c3);
}

#define OUT(v) (sc ? (v) * g : (v))

/* the j = 0 butterflies of stage q, with the check of t2() */
FX_INLINE float t4(float *x, uint32_t n, uint32_t q, float g, bool sc,
                   bool ck) {
  const uint32_t qs = 2U * q;
  float c0 = 0.0f, c1 = 0.0f, c2 = 0.0f, c3 = 0.0f;
  for (uint32_t k = n >> (lg2(q) + 2U); k != 0U; k--) {
    float x0r = x[0], x0i = x[1], x1r = x[qs], x1i = x[qs + 1U];
    float x2r = x[2U * qs], x2i = x[2U * qs + 1U];
    float x3r = x[3U * qs], x3i = x[3U * qs + 1U];
    if (ck) {
      c0 = chk(chk(c0, x0r), x2r);
      c1 = chk(chk(c1, x0i), x2i);
      c2 = chk(chk(c2, x1r), x3r);
      c3 = chk(chk(c3, x1i), x3i);
    }
    float ar = x0r + x1r, ai = x0i + x1i, br = x0r - x1r, bi = x0i - x1i;
    float cr = x2r + x3r, ci = x2i + x3i, dr = x2r - x3r, di = x2i - x3i;
    x[0] = OUT(ar + cr);
    x[1] = OUT(ai + ci);
    x[qs] = OUT(br + di);
    x[qs + 1U] = OUT(bi - dr);
    x[2U * qs] = OUT(ar - cr);
    x[2U * qs + 1U] = OUT(ai - ci);
    x[3U * qs] = OUT(br - di);
    x[3U * qs + 1U] = OUT(bi + dr);
    x += 4U * qs;
  }
  return (c0 + c1) + (c2 + c3);
}

/* x (c - i s), with the product by c fused */
FX_INLINE void mulw(float xr, float xi, float c, float s, float *pr,
                    float *pi) {
  *pr = fx_fmaf(xr, c, xi * s);
  *pi = fx_fmaf(xi, c, -(xr * s));
}

/* one j down the groups, with W^2j on x1, W^j on x2 and W^3j on x3 */
FX_INLINE void bfly(float *p, uint32_t ng, uint32_t qs, float c1, float s1,
                    float c2, float s2, float c3, float s3) {
  for (uint32_t k = ng; k != 0U; k--) {
    float p1r, p1i, p2r, p2i, p3r, p3i;
    mulw(p[qs], p[qs + 1U], c2, s2, &p1r, &p1i);
    mulw(p[2U * qs], p[2U * qs + 1U], c1, s1, &p2r, &p2i);
    mulw(p[3U * qs], p[3U * qs + 1U], c3, s3, &p3r, &p3i);
    float x0r = p[0], x0i = p[1];
    float ar = x0r + p1r, ai = x0i + p1i, br = x0r - p1r, bi = x0i - p1i;
    float cr = p2r + p3r, ci = p2i + p3i, dr = p2r - p3r, di = p2i - p3i;
    p[0] = ar + cr;
    p[1] = ai + ci;
    p[qs] = br + di;
    p[qs + 1U] = bi - dr;
    p[2U * qs] = ar - cr;
    p[2U * qs + 1U] = ai - ci;
    p[3U * qs] = br - di;
    p[3U * qs + 1U] = bi + dr;
    p += 4U * qs;
  }
}

/* j = 1..q-1, with j and q - j sharing one fold */
static void r4f(float *x, uint32_t n, uint32_t q) {
  const uint32_t qs = 2U * q, ng = n >> (lg2(q) + 2U), step = QP >> lg2(q);
  for (uint32_t j = 1U; 2U * j <= q; j++) {
    float c1, s1, c2, s2, c3, s3;
    uint32_t a = j * step;
    FX_OPAQUE(a);
    tw(a, &c1, &s1);
    tw(2U * a, &c2, &s2);
    tw(3U * a, &c3, &s3);
    bfly(x + 2U * j, ng, qs, c1, s1, c2, s2, c3, s3);
    if (2U * j < q) {
      bfly(x + 2U * (q - j), ng, qs, s1, c1, -c2, s2, -s3, -c3);
    }
  }
}

FX_INLINE float cfft(float *x, uint32_t n, float g, bool sc, bool ck) {
  uint32_t q = 1U;
  float c;
  if (n > 2U) {
    rev(x, n);
  }
  if ((fx_clz(n) & 1U) == 0U) { /* log2 n odd */
    c = t2(x, n, g, sc, ck);
    q = 2U;
  } else {
    c = t4(x, n, 1U, g, sc, ck);
    q = 4U;
  }
  for (; q < n; q *= 4U) {
    t4(x, n, q, 1.0f, false, false);
    r4f(x, n, q);
  }
  return c;
}

static float cfft_fwd_ck(float *x, uint32_t n) {
  return cfft(x, n, 1.0f, false, true);
}

static void cfft_fwd(float *x, uint32_t n) {
  (void)cfft(x, n, 1.0f, false, false);
}

/* a = Z[k], b = Z[m - k], W = c - i s: X[k] = (a + conj b + W (a - conj b) / i)
 * / 2, X[m - k] its conj mirror */
static void split(float *x, uint32_t n) {
  const uint32_t m = n / 2U, step = 4U * QP >> lg2(n);
  float ar = x[0], ai = x[1];
  x[0] = ar + ai;
  x[1] = ar - ai;
  x[m + 1U] = -x[m + 1U];
  float *lo = x + 2, *hp = x + 2U * (m - 1U);
  for (uint32_t i = 1U; i < m / 2U; i++) {
    float s = twf(TAB[i * step]), c = twf(TAB[QP - i * step]);
    float pr = lo[0], pi = lo[1], qr = hp[0], qi = hp[1];
    float er = pr + qr, ei = pi - qi, u = pi + qi, d = pr - qr;
    float br = fx_fmaf(c, u, -(s * d)), bi = -fx_fmaf(c, d, s * u);
    lo[0] = (er + br) * 0.5f;
    lo[1] = (ei + bi) * 0.5f;
    hp[0] = (er - br) * 0.5f;
    hp[1] = (bi - ei) * 0.5f;
    lo += 2;
    hp -= 2;
  }
}

/* p = X[k], r = X[m - k]: 2Z[k] = p + conj r + i conj(W) (p - conj r), and
 * 2Z[m - k], in each other's slot, times g = 1/n; with the check of t2() */
static float join(float *x, uint32_t n) {
  const uint32_t m = n / 2U, step = 4U * QP >> lg2(n);
  const float g = 1.0f / (float)n, g2 = 2.0f * g;
  float ar = x[0], ai = x[1], mr = x[m], mi = x[m + 1U];
  float c0 = chk(0.0f, ar), c1 = chk(0.0f, ai);
  float c2 = chk(0.0f, mr), c3 = chk(0.0f, mi);
  x[0] = (ar + ai) * g;
  x[1] = (ar - ai) * g;
  x[m] = mr * g2;
  x[m + 1U] = -mi * g2;
  float *lo = x + 2, *hp = x + 2U * (m - 1U);
  for (uint32_t i = 1U; i < m / 2U; i++) {
    float s = twf(TAB[i * step]), c = twf(TAB[QP - i * step]);
    float pr = lo[0], pi = lo[1], qr = hp[0], qi = hp[1];
    c0 = chk(c0, pr);
    c1 = chk(c1, pi);
    c2 = chk(c2, qr);
    c3 = chk(c3, qi);
    float er = pr + qr, ei = pi - qi, dr = pr - qr, di = pi + qi;
    float or_ = fx_fmaf(c, dr, -(s * di)), oi = fx_fmaf(s, dr, c * di);
    hp[0] = (er - oi) * g;
    hp[1] = (ei + or_) * g;
    lo[0] = (er + oi) * g;
    lo[1] = (or_ - ei) * g;
    lo += 2;
    hp -= 2;
  }
  return (c0 + c1) + (c2 + c3);
}

void fd_cfft_f32(fd_cf32 *x, uint32_t n, fd_cq31 *work) {
  FX_ASSERT(fd_fft_size_ok(n, 2U));
  (void)work;
  float *f = (float *)(void *)x;
  if (FX_UNLIKELY(cfft_fwd_ck(f, n) != 0.0f)) {
    spoil(f, 2U * n);
  }
}

/* IDFT(x)[k] = DFT(x)[n - k] / n */
void fd_icfft_f32(fd_cf32 *x, uint32_t n, fd_cq31 *work) {
  FX_ASSERT(fd_fft_size_ok(n, 2U));
  (void)work;
  float *f = (float *)(void *)x;
  if (FX_UNLIKELY(cfft(f, n, 1.0f / (float)n, true, true) != 0.0f)) {
    spoil(f, 2U * n);
  } else {
    flip(f, n);
  }
}

void fd_rfft_f32(float *x, uint32_t n, fm_q31 *work) {
  FX_ASSERT(fd_fft_size_ok(n, 4U));
  (void)work;
  if (FX_UNLIKELY(cfft_fwd_ck(x, n / 2U) != 0.0f)) {
    spoil(x, n);
  } else {
    split(x, n);
  }
}

void fd_irfft_f32(float *x, uint32_t n, fm_q31 *work) {
  FX_ASSERT(fd_fft_size_ok(n, 4U));
  (void)work;
  if (FX_UNLIKELY(join(x, n) != 0.0f)) {
    spoil(x, n);
  } else {
    cfft_fwd(x, n / 2U);
  }
}
#else
/* m floats into w at their exponent; 0 for a NaN or inf */
static int32_t in(const float *x, int32_t *w, uint32_t m, int32_t *e) {
  *e = fd_bfp_exp(x, m);
  if (FX_UNLIKELY(*e == FD_BFP_BAD)) {
    return 0;
  }
  fd_bfp_to_q31(x, w, m, *e);
  return 1;
}

typedef int32_t (*Q31Fn)(int32_t *w, uint32_t n);

static int32_t c_fwd(int32_t *w, uint32_t n) {
  return fd_cfft_q31((fd_cq31 *)(void *)w, n);
}
static int32_t c_inv(int32_t *w, uint32_t n) {
  return fd_icfft_q31((fd_cq31 *)(void *)w, n);
}

static void fft_run(float *x, int32_t *w, uint32_t n, uint32_t m, Q31Fn f) {
  int32_t e;
  if (!in(x, w, m, &e)) {
    spoil(x, m);
    return;
  }
  fd_bfp_to_f32(w, x, m, f(w, n) + e);
}

void fd_cfft_f32(fd_cf32 *x, uint32_t n, fd_cq31 *work) {
  fft_run((float *)(void *)x, (int32_t *)(void *)work, n, 2U * n, c_fwd);
}

void fd_icfft_f32(fd_cf32 *x, uint32_t n, fd_cq31 *work) {
  fft_run((float *)(void *)x, (int32_t *)(void *)work, n, 2U * n, c_inv);
}

void fd_rfft_f32(float *x, uint32_t n, fm_q31 *work) {
  fft_run(x, work, n, n, fd_rfft_q31);
}

void fd_irfft_f32(float *x, uint32_t n, fm_q31 *work) {
  fft_run(x, work, n, n, fd_irfft_q31);
}
#endif
