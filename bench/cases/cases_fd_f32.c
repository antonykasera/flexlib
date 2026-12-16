/**
 * @file cases_fd_f32.c
 * @brief Bench cases for float blocks and CMSIS-DSP's f32 functions
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../../internal/fm_sum.h"
#include "../../internal/fx_build.h"
#include "bench.h"
#include "fd_bfp.h"
#include "fd_biquad.h"
#include "fd_corr.h"
#include "fd_fft.h"
#include "fd_fir.h"
#include "fd_vec.h"
#include "fx_arch.h"
#ifdef BENCH_HAVE_CMSIS_DSP
#include "arm_const_structs.h"
#include "arm_math.h"
#endif

#define NB 256U
#define T 32U
#define BLK 64U
#define SEC 4U
#define POOL 512U

static float pool[POOL]; /* (-1, 1) */
static int32_t pool31[NB + 64U];

/* CMSIS's sign for a1, a2 */
static const float bq_c[5U * SEC] = {
    0.0675f, 0.135f,  0.0675f, 1.1430f, -0.4128f, 0.0675f, 0.135f,
    0.0675f, 1.1430f, -0.4128f, 0.0675f, 0.135f,  0.0675f, 1.1430f,
    -0.4128f, 0.0675f, 0.135f,  0.0675f, 1.1430f, -0.4128f};

typedef union {
  float f[2U * POOL];
  int32_t q[NB];
  struct {
    float x[POOL];
    int32_t w[POOL];
  } t;
} Work;
_Static_assert(sizeof(Work) <= BENCH_SCRATCH_SIZE, "work in the scratch");
#define work (*(Work *)(void *)bench_scratch)

static void setup(void) {
  static bool done;
  if (done) {
    return;
  }
  done = true;
  uint32_t s = 0x2468ACEU;
  for (unsigned i = 0U; i < POOL; i++) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    pool[i] = (float)(int32_t)s * 0x1p-31f;
  }
  fd_bfp_to_q31(pool, pool31, NB + 64U, 0);
}

static inline uint32_t in_off(uint32_t u) {
  setup();
  return u % 64U;
}

#define OUT(bytes) h = bench_hash(h, &work, (bytes))

#define BLOCK(name, call, bytes, before)                                       \
  BENCH_UNARY_DEF(name, uint32_t, in_off, uint32_t, ((call), 0U), OUT(bytes),  \
                  before)

/* fd_fir_f32 (A) and the exact sum per product (B) */

static float hf[T];
static fm_q31 fhq[T], fst[T - 1U + BLK];
static float fxs[T - 1U + BLK];
static FD_FirF32 fir;
static int32_t bhm[T], bhe[T], bxm[T - 1U + BLK], bxe[T - 1U + BLK];
#if FX_FPU_PATH
static float hr[T], f1s[T - 1U + BLK];
#endif

static void fir_init(void) {
  static bool done;
  if (done) {
    return;
  }
  done = true;
  setup();
  for (unsigned i = 0U; i < T; i++) {
    hf[i] = pool[i] * (1.0f / 16.0f);
  }
  fd_fir_init_f32(&fir, hf, fhq, T, fxs, fst, FD_FIR_STATE_LEN(T, BLK));
  for (unsigned k = 0U; k < T; k++) { /* oldest first */
    uint32_t b, bad = 0U;
    memcpy(&b, &hf[T - 1U - k], sizeof b);
    bhm[k] = fm_unp_f32(b, 5U, &bhe[k], &bad);
  }
#if FX_FPU_PATH
  for (unsigned k = 0U; k < T; k++) {
    hr[k] = hf[T - 1U - k];
  }
#endif
}

static inline uint32_t in_off_f(uint32_t u) {
  fir_init();
  return u % 64U;
}

/* steady state: |x| < 1 settles at E = 0 */
static void steady(void) {
  fd_fir_reset_f32(&fir);
  memset(fst, 0, sizeof fst); /* reset clears only the history */
  fir.es = 0;
  fir.since = 0U;
}

static void fprep(void) {
  steady();
  fir.fir.w = fir.fir.len;
  memset(bxm, 0, sizeof bxm);
  memset(bxe, 0, sizeof bxe);
#if FX_FPU_PATH
  memset(f1s, 0, sizeof f1s);
#endif
}

static void fprep_one(void) {
  steady();
  fir.fir.w = fir.fir.len - 1U;
}

/* 5 + 4 bits of headroom: 32 products fit 64 bits */
BENCH_CALL static void fir_b(const float *x, float *y) {
  int32_t *m = bxm, *e = bxe;
  FX_OPAQUE(m);
  for (uint32_t i = 0U; i < T - 1U; i++) {
    m[i] = m[i + BLK];
    e[i] = e[i + BLK];
  }
  for (uint32_t i = 0U; i < BLK; i++) {
    uint32_t b, bad = 0U;
    memcpy(&b, &x[i], sizeof b);
    m[T - 1U + i] = fm_unp_f32(b, 4U, &e[T - 1U + i], &bad);
  }
  for (uint32_t i = 0U; i < BLK; i++) {
    int32_t em;
    int64_t s = fm_sum_f32_s(bhm, bhe, m + i, e + i, 1U, T, &em);
    uint32_t b = fm_f32_of_sum(s, em + 4);
    memcpy(&y[i], &b, sizeof b);
  }
}

#define FBLOCK(name, call)                                                     \
  BENCH_UNARY_DEF(name, uint32_t, in_off_f, uint32_t, ((call), 0U),            \
                  OUT(BLK * 4U), fprep())

FBLOCK(b_fir, fd_fir_f32(&fir, pool + x, work.f, BLK))
FBLOCK(b_fir_b, fir_b(pool + x, work.f))

#if FX_FPU_PATH
BENCH_CALL static void fir_p1(const float *x, float *y) {
  float *s = f1s;
  FX_OPAQUE(s);
  for (uint32_t i = 0U; i < T - 1U; i++) {
    s[i] = s[i + BLK];
  }
  for (uint32_t i = 0U; i < BLK; i++) {
    s[T - 1U + i] = x[i];
  }
  for (uint32_t j = 0U; j < BLK; j++) {
    float a = 0.0f;
    for (uint32_t k = 0U; k < T; k++) {
      a = fx_fmaf(hr[k], s[j + k], a);
    }
    y[j] = a;
  }
}

FBLOCK(b_fir_p1, fir_p1(pool + x, work.f))

BENCH_CALL static void fir_ma(const float *x, float *y) {
  float *s = f1s;
  FX_OPAQUE(s);
  for (uint32_t i = 0U; i < T - 1U; i++) {
    s[i] = s[i + BLK];
  }
  for (uint32_t i = 0U; i < BLK; i++) {
    s[T - 1U + i] = x[i];
  }
  for (uint32_t j = 0U; j < BLK; j += 4U) {
    const float *p = s + j;
    float a0 = 0.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float x0 = p[0], x1 = p[1], x2 = p[2];
    for (uint32_t k = 0U; k < T; k++) {
      float c = hr[k], x3 = p[k + 3U];
      a0 += c * x0;
      a1 += c * x1;
      a2 += c * x2;
      a3 += c * x3;
      x0 = x1;
      x1 = x2;
      x2 = x3;
    }
    y[j] = a0;
    y[j + 1U] = a1;
    y[j + 2U] = a2;
    y[j + 3U] = a3;
  }
}

FBLOCK(b_fir_ma, fir_ma(pool + x, work.f))

#define U4(M)                                                                  \
  BENCH_CALL static void fir_u4##M(const float *x, float *y) {                 \
    float *s = f1s;                                                            \
    FX_OPAQUE(s);                                                              \
    for (uint32_t i = 0U; i < T - 1U; i++) {                                   \
      s[i] = s[i + BLK];                                                       \
    }                                                                          \
    for (uint32_t i = 0U; i < BLK; i++) {                                      \
      s[T - 1U + i] = x[i];                                                    \
    }                                                                          \
    for (uint32_t j = 0U; j < BLK; j += 4U) {                                  \
      const float *p = s + j;                                                  \
      float a0 = 0.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;                        \
      float x0 = p[0], x1 = p[1], x2 = p[2];                                   \
      for (uint32_t k = 0U; k < T; k += 4U) {                                  \
        float c0 = hr[k], c1 = hr[k + 1U], c2 = hr[k + 2U], c3 = hr[k + 3U];   \
        float x3 = p[k + 3U], x4 = p[k + 4U], x5 = p[k + 5U], x6 = p[k + 6U];  \
        a0 = M(c0, x0, a0); a1 = M(c0, x1, a1);                                \
        a2 = M(c0, x2, a2); a3 = M(c0, x3, a3);                                \
        a0 = M(c1, x1, a0); a1 = M(c1, x2, a1);                                \
        a2 = M(c1, x3, a2); a3 = M(c1, x4, a3);                                \
        a0 = M(c2, x2, a0); a1 = M(c2, x3, a1);                                \
        a2 = M(c2, x4, a2); a3 = M(c2, x5, a3);                                \
        a0 = M(c3, x3, a0); a1 = M(c3, x4, a1);                                \
        a2 = M(c3, x5, a2); a3 = M(c3, x6, a3);                                \
        x0 = x4;                                                               \
        x1 = x5;                                                               \
        x2 = x6;                                                               \
      }                                                                        \
      y[j] = a0;                                                               \
      y[j + 1U] = a1;                                                          \
      y[j + 2U] = a2;                                                          \
      y[j + 3U] = a3;                                                          \
    }                                                                          \
  }
#define MA(c, x, a) ((a) + (c) * (x))
U4(fx_fmaf)
U4(MA)

FBLOCK(b_fir_u4f, fir_u4fx_fmaf(pool + x, work.f))
FBLOCK(b_fir_u4m, fir_u4MA(pool + x, work.f))
#endif
BENCH_UNARY_DEF(b_fir_sample, uint32_t, in_off_f, float,
                fd_fir_sample_f32(&fir, pool[x]), (void)0, fprep_one())

BENCH_UNARY(b_exp, uint32_t, in_off, int32_t, fd_bfp_exp(pool + x, NB))
BLOCK(b_to_q31, fd_bfp_to_q31(pool + x, work.q, NB, 0), NB * 4U, (void)0)
BLOCK(b_to_f32, fd_bfp_to_f32(pool31 + x, work.f, NB, 0), NB * 4U, (void)0)

#ifdef BENCH_HAVE_CMSIS_DSP
static float fir_st[T - 1U + BLK];
static arm_fir_instance_f32 cfir;
static float bq_df2t[2U * SEC];
static arm_biquad_cascade_df2T_instance_f32 cbq;
static arm_rfft_fast_instance_f32 crfft;

static void cmsis_init(void) {
  static bool done;
  if (!done) {
    done = true;
    fir_init();
    arm_fir_init_f32(&cfir, T, hf, fir_st, BLK);
    arm_biquad_cascade_df2T_init_f32(&cbq, SEC, bq_c, bq_df2t);
    (void)arm_rfft_fast_init_512_f32(&crfft);
  }
}

static inline uint32_t in_off_c(uint32_t u) {
  cmsis_init();
  return u % 64U;
}

static void cprep(void) {
  memset(fir_st, 0, sizeof fir_st);
  memset(bq_df2t, 0, sizeof bq_df2t);
}

static void cload(void) { memcpy(work.f, pool, sizeof pool); }

#define CBLOCK(name, call, bytes, before)                                      \
  BENCH_UNARY_DEF(name, uint32_t, in_off_c, uint32_t, ((call), 0U),            \
                  OUT(bytes), before)

FX_INLINE float dot(const float *a, const float *b) {
  float r;
  arm_dot_prod_f32(a, b, BLK, &r);
  return r;
}
FX_INLINE float power(const float *a) {
  float r;
  arm_power_f32(a, BLK, &r);
  return r;
}
FX_INLINE float mean(const float *a) {
  float r;
  arm_mean_f32(a, BLK, &r);
  return r;
}
FX_INLINE float rms(const float *a) {
  float r;
  arm_rms_f32(a, BLK, &r);
  return r;
}

CBLOCK(c_fir, arm_fir_f32(&cfir, pool + x, work.f, BLK), BLK * 4U, cprep())
CBLOCK(c_biquad, arm_biquad_cascade_df2T_f32(&cbq, pool + x, work.f, BLK),
       BLK * 4U, cprep())
CBLOCK(c_cfft, arm_cfft_f32(&arm_cfft_sR_f32_len256, work.f, 0U, 1U),
       2U * 256U * 4U, cload())
CBLOCK(c_rfft, arm_rfft_fast_f32(&crfft, work.f, work.f + POOL, 0U),
       POOL * 4U, cload())
CBLOCK(c_add, arm_add_f32(pool + x, pool + 64U + x, work.f, BLK), BLK * 4U,
       (void)0)
CBLOCK(c_mult, arm_mult_f32(pool + x, pool + 64U + x, work.f, BLK), BLK * 4U,
       (void)0)
CBLOCK(c_abs, arm_abs_f32(pool + x, work.f, BLK), BLK * 4U, (void)0)
BENCH_UNARY(c_dot, uint32_t, in_off_c, float, dot(pool + x, pool + 64U + x))
BENCH_UNARY(c_power, uint32_t, in_off_c, float, power(pool + x))
BENCH_UNARY(c_mean, uint32_t, in_off_c, float, mean(pool + x))
BENCH_UNARY(c_rms, uint32_t, in_off_c, float, rms(pool + x))
#endif

static void tload(void) { memcpy(work.t.x, pool, sizeof pool); }

static int32_t bq_cu[10U * SEC], bq_st[FD_BIQUAD_F32_STATE_LEN(SEC)];
static FD_BiquadF32 bq;

static void bq_prep(void) {
  static bool done;
  if (!done) {
    done = true;
    fd_biquad_init_f32(&bq, bq_c, bq_cu, SEC, bq_st);
  }
  fd_biquad_reset_f32(&bq);
}

#define EBLOCK(name, call)                                                     \
  BENCH_UNARY_DEF(name, uint32_t, in_off, uint32_t, ((call), 0U),              \
                  OUT(BLK * 4U), (void)0)

BENCH_UNARY_DEF(b_biquad, uint32_t, in_off, uint32_t,
                (fd_biquad_f32(&bq, pool + x, work.f, BLK), 0U), OUT(BLK * 4U),
                bq_prep())

#if FX_FPU_PATH
static float bqh[2U * SEC + 2U], bqd[2U * SEC];

static void bqh_prep(void) {
  memset(bqh, 0, sizeof bqh);
  memset(bqd, 0, sizeof bqd);
}

BENCH_CALL static void biquad_o(const float *x, float *y) {
  float *h = bqh;
  FX_OPAQUE(h);
  for (uint32_t i = 0U; i < BLK; i++) {
    float v = x[i];
    for (uint32_t k = 0U; k < SEC; k++) {
      const float *q = bq_c + 5U * k;
      float *g = h + 2U * k;
      float t = q[0] * v;
      t = fx_fmaf(q[1], g[0], t);
      t = fx_fmaf(q[2], g[1], t);
      t = fx_fmaf(q[4], g[3], t);
      t = fx_fmaf(q[3], g[2], t);
      g[1] = g[0];
      g[0] = v;
      v = t;
    }
    h[2U * SEC + 1U] = h[2U * SEC];
    h[2U * SEC] = v;
    y[i] = v;
  }
}

BENCH_CALL static void biquad_d2(const float *x, float *y) {
  float *d = bqd;
  FX_OPAQUE(d);
  for (uint32_t k = 0U; k < SEC; k++) {
    const float *q = bq_c + 5U * k;
    const float b0 = q[0], b1 = q[1], b2 = q[2], a1 = q[3], a2 = q[4];
    float d1 = d[2U * k], d2 = d[2U * k + 1U];
    const float *in = k == 0U ? x : y;
    for (uint32_t i = 0U; i < BLK; i++) {
      float v = in[i];
      float t = fx_fmaf(b0, v, d1);
      d1 = fx_fmaf(b1, v, fx_fmaf(a1, t, d2));
      d2 = fx_fmaf(b2, v, a2 * t);
      y[i] = t;
    }
    d[2U * k] = d1;
    d[2U * k + 1U] = d2;
  }
}

BENCH_CALL static void biquad_r(const float *x, float *y) {
  float *h = bqh;
  FX_OPAQUE(h);
  for (uint32_t k = 0U; k < SEC; k++) {
    const float *q = bq_c + 5U * k;
    const float b0 = q[0], b1 = q[1], b2 = q[2], a1 = q[3], a2 = q[4];
    float *g = h + 2U * k;
    float x1 = g[0], x2 = g[1], y1 = g[2], y2 = g[3];
    const float *in = k == 0U ? x : y;
    for (uint32_t i = 0U; i < BLK; i++) {
      float v = in[i];
      float t = b0 * v;
      t = fx_fmaf(b1, x1, t);
      t = fx_fmaf(b2, x2, t);
      t = fx_fmaf(a1, y1, t);
      t = fx_fmaf(a2, y2, t);
      x2 = x1;
      x1 = v;
      y2 = y1;
      y1 = t;
      y[i] = t;
    }
    g[0] = x1;
    g[1] = x2;
    if (k + 1U == SEC) {
      g[2] = y1;
      g[3] = y2;
    }
  }
}

BENCH_UNARY_DEF(b_biquad_r, uint32_t, in_off, uint32_t,
                (biquad_r(pool + x, work.f), 0U), OUT(BLK * 4U), bqh_prep())
BENCH_UNARY_DEF(b_biquad_o, uint32_t, in_off, uint32_t,
                (biquad_o(pool + x, work.f), 0U), OUT(BLK * 4U), bqh_prep())
BENCH_UNARY_DEF(b_biquad_d2, uint32_t, in_off, uint32_t,
                (biquad_d2(pool + x, work.f), 0U), OUT(BLK * 4U), bqh_prep())
#endif
EBLOCK(b_add, fd_add_f32(pool + x, pool + 64U + x, work.f, BLK))
EBLOCK(b_mul, fd_mul_f32(pool + x, pool + 64U + x, work.f, BLK))
EBLOCK(b_abs, fd_abs_f32(pool + x, work.f, BLK))

#define TBLOCK(name, call)                                                     \
  BENCH_UNARY_DEF(name, uint32_t, in_off, uint32_t, ((call), 0U),              \
                  h = bench_hash(h, work.t.x, sizeof work.t.x), tload())

TBLOCK(b_cfft, fd_cfft_f32((fd_cf32 *)(void *)work.t.x, 256U,
                           (fd_cq31 *)(void *)work.t.w))
TBLOCK(b_icfft, fd_icfft_f32((fd_cf32 *)(void *)work.t.x, 256U,
                             (fd_cq31 *)(void *)work.t.w))
TBLOCK(b_rfft, fd_rfft_f32(work.t.x, 512U, work.t.w))
TBLOCK(b_irfft, fd_irfft_f32(work.t.x, 512U, work.t.w))
BENCH_UNARY(b_dot, uint32_t, in_off, float,
            fd_dot_f32(pool + x, pool + 64U + x, BLK))
BENCH_UNARY(b_power, uint32_t, in_off, float, fd_power_f32(pool + x, BLK))
BENCH_UNARY(b_sum, uint32_t, in_off, float, fd_sum_f32(pool + x, BLK))
BENCH_UNARY(b_mean, uint32_t, in_off, float, fd_mean_f32(pool + x, BLK))
BENCH_UNARY(b_rms, uint32_t, in_off, float, fd_rms_f32(pool + x, BLK))

#if FX_FPU_PATH
BENCH_CALL static float dot_p1(const float *a, const float *b, uint32_t n) {
  float s = 0.0f;
  for (uint32_t i = 0U; i < n; i++) {
    s = fx_fmaf(a[i], b[i], s);
  }
  return s;
}

BENCH_CALL static float dot_k(const float *a, const float *b, uint32_t n) {
  float s = 0.0f, c = 0.0f;
  for (uint32_t i = 0U; i < n; i++) {
    float p = a[i] * b[i], pe = fx_fmaf(a[i], b[i], -p);
    float t = s + p, z = t - s;
    c += ((s - (t - z)) + (p - z)) + pe;
    s = t;
  }
  return s + c;
}

BENCH_CALL static float dot_ma(const float *a, const float *b, uint32_t n) {
  float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
  for (uint32_t i = 0U; i < n; i += 4U) {
    s0 += a[i] * b[i];
    s1 += a[i + 1U] * b[i + 1U];
    s2 += a[i + 2U] * b[i + 2U];
    s3 += a[i + 3U] * b[i + 3U];
  }
  return (s0 + s1) + (s2 + s3);
}

BENCH_UNARY(b_dot_ma, uint32_t, in_off, float,
            dot_ma(pool + x, pool + 64U + x, BLK))
BENCH_UNARY(b_dot_p1, uint32_t, in_off, float,
            dot_p1(pool + x, pool + 64U + x, BLK))
BENCH_UNARY(b_dot_k, uint32_t, in_off, float,
            dot_k(pool + x, pool + 64U + x, BLK))
#endif

/* conv / corr 64 x 64; B: fd_dot_f32 per lag over the overlap */

BENCH_CALL static void corr_b(const float *a, const float *b, float *y) {
  for (int32_t l = 1 - (int32_t)BLK; l < (int32_t)BLK; l++) {
    uint32_t ia = l > 0 ? (uint32_t)l : 0U, ib = l < 0 ? (uint32_t)-l : 0U;
    *y++ = fd_dot_f32(a + ia, b + ib, BLK - ia - ib);
  }
}

#define XBLOCK(name, call)                                                     \
  BENCH_UNARY_DEF(name, uint32_t, in_off, uint32_t, ((call), 0U),              \
                  OUT((2U * BLK - 1U) * 4U), (void)0)

XBLOCK(b_conv, fd_conv_f32(pool + x, BLK, pool + 256U + x, BLK, work.t.x,
                           work.t.w))
XBLOCK(b_corr, fd_corr_f32(pool + x, BLK, pool + 256U + x, BLK,
                           1 - (int32_t)BLK, 2U * BLK - 1U, work.t.x, work.t.w))
XBLOCK(b_corr_b, corr_b(pool + x, pool + 256U + x, work.t.x))
#if FX_FPU_PATH
BENCH_CALL static void conv_g1(const float *a, const float *b, float *y) {
  float bad = 0.0f;
  for (uint32_t i = 0U; i < BLK; i++) {
    bad += (a[i] - a[i]) + (b[i] - b[i]);
  }
  if (bad != 0.0f) {
    return;
  }
  for (int32_t s = 1 - (int32_t)BLK; s < (int32_t)BLK; s++) {
    int32_t lo = s < 0 ? -s : 0;
    int32_t hi = (int32_t)BLK - 1 - s < (int32_t)BLK - 1 ? (int32_t)BLK - 1 - s
                                                         : (int32_t)BLK - 1;
    float acc = 0.0f;
    for (int32_t p = lo; p <= hi; p++) {
      acc = fx_fmaf(b[(int32_t)BLK - 1 - p], a[s + p], acc);
    }
    *y++ = acc;
  }
}

XBLOCK(b_conv_g1, conv_g1(pool + x, pool + 256U + x, work.t.x))
#endif
#ifdef BENCH_HAVE_CMSIS_DSP
XBLOCK(c_conv, arm_conv_f32(pool + x, BLK, pool + 256U + x, BLK, work.t.x))
XBLOCK(c_corr,
       arm_correlate_f32(pool + x, BLK, pool + 256U + x, BLK, work.t.x))
#endif

static const BenchCase cases[] = {
    {"fd_bfp_exp, 256 floats", "flexlib", b_exp, true},
    {"fd_bfp_to_q31, 256 floats", "flexlib", b_to_q31, true},
    {"fd_bfp_to_f32, 256 floats", "flexlib", b_to_f32, true},
    {"fd_fir_f32, 32 taps x 64", "flexlib", b_fir, true},
    {"fir f32 exact sum per product (B)", "candidate", b_fir_b, true},
#if FX_FPU_PATH
    {"fir f32, one output a pass", "candidate", b_fir_p1, true},
    {"fir f32, four outputs a pass, VMUL and VADD", "candidate", b_fir_ma, true},
    {"fir f32, four outputs and four taps a pass, VFMA", "candidate", b_fir_u4f,
     true},
    {"fir f32, four outputs and four taps a pass, VMUL and VADD", "candidate",
     b_fir_u4m, true},
#endif
    {"fd_fir_sample_f32, 32 taps", "flexlib", b_fir_sample, true},
    {"fd_cfft_f32, 256", "flexlib", b_cfft, true},
    {"fd_icfft_f32, 256", "flexlib", b_icfft, true},
    {"fd_rfft_f32, 512", "flexlib", b_rfft, true},
    {"fd_irfft_f32, 512", "flexlib", b_irfft, true},
    {"fd_dot_f32, 64", "flexlib", b_dot, true},
    {"fd_power_f32, 64", "flexlib", b_power, true},
    {"fd_sum_f32, 64", "flexlib", b_sum, true},
    {"fd_mean_f32, 64", "flexlib", b_mean, true},
    {"fd_rms_f32, 64", "flexlib", b_rms, true},
#if FX_FPU_PATH
    {"dot f32 64, one accumulator", "candidate", b_dot_p1, true},
    {"dot f32 64, four sums, VMUL and VADD", "candidate", b_dot_ma, true},
    {"dot f32 64, compensated (Dot2)", "candidate", b_dot_k, true},
#endif
    {"fd_biquad_f32, 4 x 64", "flexlib", b_biquad, true},
#if FX_FPU_PATH
    {"biquad f32, a sample through all sections a pass", "candidate", b_biquad_o,
     true},
    {"biquad f32, DF2T, a section a pass", "candidate", b_biquad_d2, true},
    {"biquad f32, a2 y2 added last, a section a pass", "candidate", b_biquad_r,
     true},
#endif
    {"fd_add_f32, 64", "flexlib", b_add, true},
    {"fd_mul_f32, 64", "flexlib", b_mul, true},
    {"fd_abs_f32, 64", "flexlib", b_abs, true},
    {"fd_conv_f32, 64 x 64", "flexlib", b_conv, true},
    {"fd_corr_f32, 64 x 64, all lags", "flexlib", b_corr, true},
    {"corr f32 exact sum per lag (fd_dot_f32)", "candidate", b_corr_b, true},
#if FX_FPU_PATH
    {"conv f32 64 x 64, one output a pass", "candidate", b_conv_g1, true},
#endif
#ifdef BENCH_HAVE_CMSIS_DSP
    {"arm_fir_f32, 32 taps x 64", "CMSIS-DSP", c_fir, false},
    {"arm_biquad_cascade_df2T_f32, 4 x 64", "CMSIS-DSP", c_biquad, false},
    {"arm_cfft_f32, 256", "CMSIS-DSP", c_cfft, false},
    {"arm_rfft_fast_f32, 512", "CMSIS-DSP", c_rfft, false},
    {"arm_dot_prod_f32, 64", "CMSIS-DSP", c_dot, false},
    {"arm_power_f32, 64", "CMSIS-DSP", c_power, false},
    {"arm_mean_f32, 64", "CMSIS-DSP", c_mean, false},
    {"arm_rms_f32, 64", "CMSIS-DSP", c_rms, false},
    {"arm_add_f32, 64", "CMSIS-DSP", c_add, false},
    {"arm_mult_f32, 64", "CMSIS-DSP", c_mult, false},
    {"arm_abs_f32, 64", "CMSIS-DSP", c_abs, false},
    {"arm_conv_f32, 64 x 64", "CMSIS-DSP", c_conv, false},
    {"arm_correlate_f32, 64 x 64", "CMSIS-DSP", c_corr, false},
#endif
};

const BenchGroup bench_group_fd_f32 = {cases, BENCH_COUNT(cases)};
