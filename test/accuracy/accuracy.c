/**
 * @file accuracy.c
 * @brief `make accuracy`
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../../internal/fx_build.h"
#include "arm_const_structs.h"
#include "arm_math.h"
#include "fd_biquad.h"
#include "fd_corr.h"
#include "fd_fft.h"
#include "fd_fir.h"
#include "fd_lms.h"
#include "fd_resample.h"
#include "fd_vec.h"
#include "fm_atan.h"
#include "fm_div.h"
#include "fm_exp.h"
#include "fm_fixed.h"
#include "fm_float.h"
#include "fm_linalg.h"
#include "fm_quat.h"
#include "fm_sqrt.h"
#include "fm_trig.h"
#include "ref_dsp.h"
#include "test_stats.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void row(const ErrStats *s, const char *impl, const char *inputs) {
  printf("| %s | %s | %s | %.3g | %.3g | %+.2g |\n", s->name, impl, inputs,
         s->max_abs, stats_mean_abs(s), stats_bias(s));
}

static void mul_q15(void) {
  ErrStats f, c;
  stats_init(&f, "multiply q15", "lsb");
  stats_init(&c, "multiply q15", "lsb");
  static q15_t a[65536], b[65536], out[65536];
  for (int32_t i = 0; i < 65536; i++) {
    b[i] = (q15_t)(i - 32768);
  }
  for (int32_t x = -32768; x < 32768; x++) {
    for (int32_t i = 0; i < 65536; i++) {
      a[i] = (q15_t)x;
    }
    arm_mult_q15(a, b, out, 65536U);
    for (int32_t i = 0; i < 65536; i++) {
      double exact = (double)x * b[i] / 32768.0;
      if (exact >= 32767.0) {
        continue; /* -1 * -1 saturates in both */
      }
      stats_add(&f, x, fm_mul_q15((fm_q15)x, b[i]) - exact);
      stats_add(&c, x, out[i] - exact);
    }
  }
  row(&f, "flexmath", "all 2^32 pairs");
  row(&c, "CMSIS-DSP", "all 2^32 pairs");
}

static void mul_q31(void) {
  ErrStats f, c;
  stats_init(&f, "multiply q31", "lsb");
  stats_init(&c, "multiply q31", "lsb");
  uint64_t st = 1U;
  for (int i = 0; i < 10000000; i++) {
    q31_t a = (q31_t)test_rng_u32(&st);
    q31_t b = (q31_t)test_rng_u32(&st);
    q31_t out;
    arm_mult_q31(&a, &b, &out, 1U);
    long double exact = (long double)a * b / 2147483648.0L;
    if (exact >= 2147483647.0L) {
      continue;
    }
    stats_add(&f, a, (double)((long double)fm_mul_q31(a, b) - exact));
    stats_add(&c, a, (double)((long double)out - exact));
  }
  row(&f, "flexmath", "10^7 random");
  row(&c, "CMSIS-DSP", "10^7 random");
}

/* float to q15 for every float in [-1, 1): error against x * 2^15 */
static void f32_to_q15(void) {
  ErrStats f, c;
  stats_init(&f, "float to q15", "lsb");
  stats_init(&c, "float to q15", "lsb");
  for (uint64_t u = 0U; u <= 0xFFFFFFFFU; u += 1U + (u & 0xFFU)) {
    float x;
    uint32_t b = (uint32_t)u;
    memcpy(&x, &b, sizeof x);
    if (!(x >= -1.0f && x < 1.0f - 1.0f / 65536.0f)) {
      continue;
    }
    q15_t out;
    arm_float_to_q15(&x, &out, 1U);
    double exact = (double)x * 32768.0;
    stats_add(&f, x, fm_f32_to_q15(x) - exact);
    stats_add(&c, x, out - exact);
  }
  row(&f, "flexmath", "floats in [-1, 1), every ~128th");
  row(&c, "CMSIS-DSP", "floats in [-1, 1), every ~128th");
}

/* q31 to float: error in ULPs of the float result */
static void q31_to_f32(void) {
  ErrStats f, c;
  stats_init(&f, "q31 to float", "ulp");
  stats_init(&c, "q31 to float", "ulp");
  for (uint64_t u = 0U; u <= 0xFFFFFFFFU; u += 1U + (u & 0xFFU)) {
    q31_t q = (q31_t)(uint32_t)u;
    float out;
    arm_q31_to_float(&q, &out, 1U);
    double exact = ldexp((double)q, -31);
    stats_add(&f, q, ulp_err_f32(fm_q31_to_f32(q), exact));
    stats_add(&c, q, ulp_err_f32(out, exact));
  }
  row(&f, "flexmath", "every ~128th q31");
  row(&c, "CMSIS-DSP", "every ~128th q31");
}

static void sqrt_q15(void) {
  ErrStats f, c;
  stats_init(&f, "sqrt q15", "lsb");
  stats_init(&c, "sqrt q15", "lsb");
  for (int32_t x = 1; x < 32768; x++) {
    q15_t out;
    arm_sqrt_q15((q15_t)x, &out);
    double exact = sqrt((double)x * 32768.0);
    stats_add(&f, x, fm_sqrt_q15((fm_q15)x) - exact);
    stats_add(&c, x, out - exact);
  }
  row(&f, "flexmath", "all 32767 positive");
  row(&c, "CMSIS-DSP", "all 32767 positive");
}

static void sqrt_q31(void) {
  ErrStats f, c;
  stats_init(&f, "sqrt q31", "lsb");
  stats_init(&c, "sqrt q31", "lsb");
  uint64_t st = 2U;
  for (int i = 0; i < 10000000; i++) {
    uint32_t u = test_rng_u32(&st);
    q31_t x = (q31_t)(u >> 1) >> (u & 31U);
    if (x <= 0) {
      continue;
    }
    q31_t out;
    arm_sqrt_q31(x, &out);
    long double exact = sqrtl((long double)x * 2147483648.0L);
    stats_add(&f, x, (double)((long double)fm_sqrt_q31(x) - exact));
    stats_add(&c, x, (double)((long double)out - exact));
  }
  row(&f, "flexmath", "10^7 random, all magnitudes");
  row(&c, "CMSIS-DSP", "10^7 random, all magnitudes");
}

/* CMSIS returns a quotient and a shift */
static void div_q15(void) {
  ErrStats f, c;
  stats_init(&f, "divide q15", "lsb");
  stats_init(&c, "divide q15", "lsb");
  for (int32_t b = -32768; b < 32768; b++) {
    for (int32_t a = -32768; a < 32768; a++) {
      if (b == 0 || abs(a) >= abs(b)) {
        continue;
      }
      q15_t out;
      int16_t sh;
      arm_divide_q15((q15_t)a, (q15_t)b, &out, &sh);
      double exact = (double)a * 32768.0 / b;
      stats_add(&f, a, fm_div_q15((fm_q15)a, (fm_q15)b) - exact);
      stats_add(&c, a, ldexp(out, sh) - exact);
    }
  }
  row(&f, "flexmath", "all pairs with abs(a) < abs(b)");
  row(&c, "CMSIS-DSP", "all pairs with abs(a) < abs(b)");
}

static void div_q31(void) {
  ErrStats f, c;
  stats_init(&f, "divide q31", "lsb");
  stats_init(&c, "divide q31", "lsb");
  uint64_t st = 3U;
  for (int i = 0; i < 10000000; i++) {
    uint32_t u = test_rng_u32(&st);
    q31_t a = (q31_t)u >> (u & 31U);
    q31_t b = (q31_t)test_rng_u32(&st);
    if (llabs((long long)a) >= llabs((long long)b)) {
      continue;
    }
    q31_t out;
    int16_t sh;
    arm_divide_q31(a, b, &out, &sh);
    long double exact = (long double)a * 2147483648.0L / b;
    stats_add(&f, a, (double)((long double)fm_div_q31(a, b) - exact));
    stats_add(&c, a, (double)(ldexpl(out, sh) - exact));
  }
  row(&f, "flexmath", "10^7 random with abs(a) < abs(b)");
  row(&c, "CMSIS-DSP", "10^7 random with abs(a) < abs(b)");
}

/* CMSIS angles are ours shifted right by one, so only even angles compare */
static void sin_q15(void) {
  ErrStats f, c;
  stats_init(&f, "sin q15", "lsb");
  stats_init(&c, "sin q15", "lsb");
  for (int32_t x = 0; x < 32768; x++) {
    uint32_t a = (uint32_t)x << 1;
    double exact = sin(6.283185307179586 * a / 65536.0) * 32768.0;
    exact = exact > 32767.0 ? 32767.0 : exact;
    stats_add(&f, a, fm_sin_q15((uint16_t)a) - exact);
    stats_add(&c, a, arm_sin_q15((q15_t)x) - exact);
  }
  row(&f, "flexmath", "all 32768 even angles");
  row(&c, "CMSIS-DSP", "all 32768 even angles");
}

static void sin_q31(void) {
  ErrStats f, c;
  stats_init(&f, "sin q31", "lsb");
  stats_init(&c, "sin q31", "lsb");
  uint64_t st = 4U;
  for (int i = 0; i < 10000000; i++) {
    uint32_t a = test_rng_u32(&st) & ~1U;
    long double exact =
        sinl(6.283185307179586476925L * a / 4294967296.0L) * 2147483648.0L;
    exact = exact > 2147483647.0L ? 2147483647.0L : exact;
    stats_add(&f, a, (double)((long double)fm_sin_q31(a) - exact));
    stats_add(&c, a,
              (double)((long double)arm_sin_q31((q31_t)(a >> 1)) - exact));
  }
  row(&f, "flexmath", "10^7 random even angles");
  row(&c, "CMSIS-DSP", "10^7 random even angles");
}

/* angle error in 2^-bits turns, mod a turn */
static double ang_err(double got_turns, double ref_rad, double turn) {
  double e = got_turns - ref_rad * (turn / 6.283185307179586);
  return e - turn * nearbyint(e / turn);
}

static void atan2_q15(void) {
  ErrStats f, c;
  stats_init(&f, "atan2 q15", "2^-16 turn");
  stats_init(&c, "atan2 q15", "2^-16 turn");
  for (int32_t y = -32768; y < 32768; y += 3) {
    for (int32_t x = -32768; x < 32768; x += 5) {
      q15_t out;
      arm_atan2_q15((q15_t)y, (q15_t)x, &out);
      double ref = atan2(y, x);
      stats_add(&f, y, ang_err(fm_atan2_q15((fm_q15)y, (fm_q15)x), ref, 65536));
      stats_add(
          &c, y,
          ang_err(out / 8192.0 * (65536 / 6.283185307179586), ref, 65536));
    }
  }
  row(&f, "flexmath", "every 3rd y, 5th x");
  row(&c, "CMSIS-DSP", "every 3rd y, 5th x");
}

static void atan2_q31(void) {
  ErrStats f, c;
  stats_init(&f, "atan2 q31", "2^-32 turn");
  stats_init(&c, "atan2 q31", "2^-32 turn");
  uint64_t st = 5U;
  for (int i = 0; i < 10000000; i++) {
    uint32_t u = test_rng_u32(&st);
    uint32_t v = test_rng_u32(&st);
    q31_t y = (q31_t)u >> (v & 31U);
    q31_t x = (q31_t)v >> (u & 31U);
    if (x == 0 && y == 0) {
      continue; /* CMSIS returns an error and no angle */
    }
    q31_t out;
    arm_atan2_q31(y, x, &out);
    double ref = atan2(y, x);
    stats_add(&f, y, ang_err(fm_atan2_q31(y, x), ref, 4294967296.0));
    stats_add(&c, y,
              ang_err(out / 536870912.0 * (4294967296.0 / 6.283185307179586),
                      ref, 4294967296.0));
  }
  row(&f, "flexmath", "10^7 random, all magnitudes, not (0, 0)");
  row(&c, "CMSIS-DSP", "10^7 random, all magnitudes, not (0, 0)");
}

/* natural log: ours is Q16.16 in and out */
static void ln_rows(void) {
  ErrStats f, c31, c15;
  stats_init(&f, "ln, Q16.16 out", "lsb");
  stats_init(&c31, "ln, q5.26 out", "lsb");
  stats_init(&c15, "ln, q4.11 out", "lsb");
  uint64_t st = 6U;
  for (int i = 0; i < 10000000; i++) {
    uint32_t u = test_rng_u32(&st);
    int32_t x = ((int32_t)(u >> 1) >> (u & 31U)) | 1;
    stats_add(&f, x, fm_ln_q16(x) - log(x / 65536.0) * 65536.0);
    q31_t out;
    arm_vlog_q31(&x, &out, 1U);
    stats_add(&c31, x, out - log(x / 2147483648.0) * 67108864.0);
  }
  for (int32_t x = 1; x < 32768; x++) {
    q15_t in = (q15_t)x, out;
    arm_vlog_q15(&in, &out, 1U);
    stats_add(&c15, x, out - log(x / 32768.0) * 2048.0);
  }
  row(&f, "flexmath", "10^7 random Q16.16, all magnitudes");
  row(&c31, "CMSIS-DSP", "10^7 random q31, all magnitudes");
  row(&c15, "CMSIS-DSP", "all 32767 positive q15");
}

static void sincos_f32(void) {
  static const char *const range[2] = {"10^7 random, x in [-pi, pi]",
                                       "10^7 random, abs(x) pi/4 .. 2^22"};
  for (int w = 0; w < 2; w++) {
    ErrStats st[8];
    const char *name[4] = {"sinf", "cosf", "sinf, absolute (2^-24)",
                           "cosf, absolute (2^-24)"};
    for (int k = 0; k < 8; k++) {
      stats_init(&st[k], name[k / 2], k < 4 ? "ulp" : "2^-24");
    }
    uint64_t rng = 7U;
    for (int i = 0; i < 10000000; i++) {
      uint32_t u = test_rng_u32(&rng);
      float x;
      if (w == 0) {
        x = (float)(int32_t)u * 1.46291807926716e-9f;
      } else {
        uint32_t b = (u << 31) | (0x3F490FDBU + (u >> 1) % 0x0AB6F025U);
        memcpy(&x, &b, sizeof x);
      }
      double ref[2] = {sin((double)x), cos((double)x)};
      float got[4] = {fm_sinf(x), arm_sin_f32(x), fm_cosf(x), arm_cos_f32(x)};
      for (int k = 0; k < 4; k++) {
        stats_add(&st[k], x, ulp_err_f32(got[k], ref[k / 2]));
        stats_add(&st[4 + k], x, ((double)got[k] - ref[k / 2]) * 16777216.0);
      }
    }
    for (int k = 0; k < 8; k++) {
      row(&st[k], k % 2 == 0 ? "flexmath" : "CMSIS-DSP", range[w]);
    }
  }
}

/* float atan2 in ULPs and absolute, on +-1 pairs and on any magnitudes */
static void atan2_f32(void) {
  static const char *const range[2] = {"10^7 random pairs in [-1, 1]",
                                       "10^7 random pairs, all magnitudes"};
  for (int w = 0; w < 2; w++) {
    ErrStats st[4];
    stats_init(&st[0], "atan2f", "ulp");
    stats_init(&st[1], "atan2f", "ulp");
    stats_init(&st[2], "atan2f, absolute (2^-24)", "2^-24");
    stats_init(&st[3], "atan2f, absolute (2^-24)", "2^-24");
    uint64_t rng = 9U;
    for (int i = 0; i < 10000000; i++) {
      uint32_t u = test_rng_u32(&rng);
      uint32_t v = test_rng_u32(&rng);
      float y;
      float x;
      if (w == 0) {
        y = (float)(int32_t)u * 4.65661287e-10f;
        x = (float)(int32_t)v * 4.65661287e-10f;
      } else {
        u = (u & 0x80FFFFFFU) | ((u >> 1) % 0x7E000000U & 0x7F000000U);
        v = (v & 0x80FFFFFFU) | ((v >> 1) % 0x7E000000U & 0x7F000000U);
        memcpy(&y, &u, sizeof y);
        memcpy(&x, &v, sizeof x);
      }
      double ref = atan2((double)y, (double)x);
      float got[2];
      got[0] = fm_atan2f(y, x);
      (void)arm_atan2_f32(y, x, &got[1]);
      for (int k = 0; k < 2; k++) {
        stats_add(&st[k], y, ulp_err_f32(got[k], ref));
        stats_add(&st[2 + k], y, ((double)got[k] - ref) * 16777216.0);
      }
    }
    for (int k = 0; k < 4; k++) {
      row(&st[k], k % 2 == 0 ? "flexmath" : "CMSIS-DSP", range[w]);
    }
  }
}

static void mat4_rows(void) {
  __extension__ typedef __int128 i128;
  ErrStats st[6];
  stats_init(&st[0], "4x4 multiply q31", "lsb");
  stats_init(&st[1], "4x4 multiply q31", "lsb");
  for (int k = 2; k < 6; k++) {
    stats_init(&st[k], "4x4 multiply f32", "ulp");
  }
  uint64_t rng = 11U;
  for (int t = 0; t < 200000; t++) {
    q31_t qa[16], qb[16], qr[2][16];
    float fa[16], fb[16], fr[2][16];
    for (int i = 0; i < 16; i++) {
      qa[i] = (q31_t)test_rng_u32(&rng) >> 2;
      qb[i] = (q31_t)test_rng_u32(&rng) >> 2;
      uint32_t u = test_rng_u32(&rng);
      uint32_t v = test_rng_u32(&rng);
      u = (u & 0x807FFFFFU) | ((123U + (u >> 23) % 8U) << 23);
      v = (v & 0x807FFFFFU) | ((123U + (v >> 23) % 8U) << 23);
      memcpy(&fa[i], &u, sizeof u);
      memcpy(&fb[i], &v, sizeof v);
    }
    if ((t & 1) != 0) { /* row 0 . */
      fa[3] = -(fa[0] * fb[0] + fa[1] * fb[4] + fa[2] * fb[8]) / fb[12];
    }
    arm_matrix_instance_q31 ma = {4U, 4U, qa}, mb = {4U, 4U, qb};
    arm_matrix_instance_q31 mr = {4U, 4U, qr[1]};
    arm_matrix_instance_f32 fma = {4U, 4U, fa}, fmb = {4U, 4U, fb};
    arm_matrix_instance_f32 fmr = {4U, 4U, fr[1]};
    (void)arm_mat_mult_q31(&ma, &mb, &mr);
    (void)arm_mat_mult_f32(&fma, &fmb, &fmr);
    fm_mat4_mul_q31(qr[0], qa, qb);
    fm_mat4_mul_f32(fr[0], fa, fb);
    for (int i = 0; i < 16; i++) {
      i128 sq = 0;
      long double sf = 0.0L;
      for (int k = 0; k < 4; k++) {
        sq += (i128)qa[i / 4 * 4 + k] * qb[k * 4 + i % 4];
        sf += (long double)fa[i / 4 * 4 + k] * (long double)fb[k * 4 + i % 4];
      }
      double exact = (double)((long double)sq / 2147483648.0L);
      for (int k = 0; k < 2; k++) {
        stats_add(&st[k], exact, qr[k][i] - exact);
        stats_add(&st[2 + 2 * (t & 1) + k], (double)sf,
                  ulp_err_f32(fr[k][i], (double)sf));
      }
    }
  }
  row(&st[0], "flexmath", "200000 random matrices in [-1/4, 1/4)");
  row(&st[1], "CMSIS-DSP", "200000 random matrices in [-1/4, 1/4)");
  row(&st[2], "flexmath", "100000 random matrices");
  row(&st[3], "CMSIS-DSP", "100000 random matrices");
  row(&st[4], "flexmath", "100000 with row 0 . column 0 nearly cancelling");
  row(&st[5], "CMSIS-DSP", "100000 with row 0 . column 0 nearly cancelling");
}

/* quaternion product and normalisation, components +-[2^-4, 2^4) */
static void quat_rows(void) {
  ErrStats st[4];
  stats_init(&st[0], "quaternion product f32", "ulp");
  stats_init(&st[1], "quaternion product f32", "ulp");
  stats_init(&st[2], "quaternion normalize f32", "ulp");
  stats_init(&st[3], "quaternion normalize f32", "ulp");
  uint64_t rng = 13U;
  for (int t = 0; t < 1000000; t++) {
    float a[4], b[4], r[2][4], n[2][4];
    long double la[4], lb[4];
    for (int i = 0; i < 4; i++) {
      uint32_t u = test_rng_u32(&rng);
      uint32_t v = test_rng_u32(&rng);
      u = (u & 0x807FFFFFU) | ((123U + (u >> 23) % 8U) << 23);
      v = (v & 0x807FFFFFU) | ((123U + (v >> 23) % 8U) << 23);
      memcpy(&a[i], &u, sizeof u);
      memcpy(&b[i], &v, sizeof v);
      la[i] = (long double)a[i];
      lb[i] = (long double)b[i];
    }
    long double p[4] = {
        la[0] * lb[0] - la[1] * lb[1] - la[2] * lb[2] - la[3] * lb[3],
        la[0] * lb[1] + la[1] * lb[0] + la[2] * lb[3] - la[3] * lb[2],
        la[0] * lb[2] - la[1] * lb[3] + la[2] * lb[0] + la[3] * lb[1],
        la[0] * lb[3] + la[1] * lb[2] - la[2] * lb[1] + la[3] * lb[0]};
    long double nn =
        sqrtl(la[0] * la[0] + la[1] * la[1] + la[2] * la[2] + la[3] * la[3]);
    FM_Quat qa, qb, qr, qn;
    memcpy(&qa, a, sizeof qa);
    memcpy(&qb, b, sizeof qb);
    fm_quat_mul(&qr, &qa, &qb);
    fm_quat_normalize(&qn, &qa);
    memcpy(r[0], &qr, sizeof qr);
    memcpy(n[0], &qn, sizeof qn);
    arm_quaternion_product_single_f32(a, b, r[1]);
    arm_quaternion_normalize_f32(a, n[1], 1U);
    for (int i = 0; i < 4; i++) {
      for (int k = 0; k < 2; k++) {
        stats_add(&st[k], (double)p[i], ulp_err_f32(r[k][i], (double)p[i]));
        stats_add(&st[2 + k], (double)nn,
                  ulp_err_f32(n[k][i], (double)(la[i] / nn)));
      }
    }
  }
  for (int k = 0; k < 4; k++) {
    row(&st[k], k % 2 == 0 ? "flexmath" : "CMSIS-DSP",
        "10^6 random quaternions");
  }
}

/* ---- flexdsp: blocks of 64 ---- */

__extension__ typedef __int128 i128;
#define BLK 64U
#define NBLK 100000

static void fill_q15(uint64_t *st, q15_t *v, unsigned n) {
  for (unsigned i = 0U; i < n; i++) {
    v[i] = (q15_t)(test_rng_u32(st) >> 16);
  }
}

static void fill_q31(uint64_t *st, q31_t *v, unsigned n) {
  for (unsigned i = 0U; i < n; i++) {
    v[i] = (q31_t)test_rng_u32(st);
  }
}

static double clampd(double v, double lo, double hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

static void fd_scale_rows(void) {
  ErrStats f, c;
  stats_init(&f, "scale q15", "lsb");
  stats_init(&c, "scale q15", "lsb");
  uint64_t st = 21U;
  q15_t x[BLK], yf[BLK], yc[BLK];
  for (int b = 0; b < NBLK; b++) {
    fill_q15(&st, x, BLK);
    q15_t k = (q15_t)(test_rng_u32(&st) >> 16);
    fd_scale_q15(x, k, 0, yf, BLK);
    arm_scale_q15(x, k, 0, yc, BLK);
    for (unsigned i = 0U; i < BLK; i++) {
      double ref = clampd((double)x[i] * k / 32768.0, -32768.0, 32767.0);
      stats_add(&f, x[i], yf[i] - ref);
      stats_add(&c, x[i], yc[i] - ref);
    }
  }
  row(&f, "flexdsp", "10^5 blocks of 64, random k");
  row(&c, "CMSIS-DSP", "10^5 blocks of 64, random k");
}

static void fd_q31_to_q15_rows(void) {
  ErrStats f, c;
  stats_init(&f, "q31 to q15", "lsb");
  stats_init(&c, "q31 to q15", "lsb");
  uint64_t st = 22U;
  q31_t x[BLK];
  q15_t yf[BLK], yc[BLK];
  for (int b = 0; b < NBLK; b++) {
    fill_q31(&st, x, BLK);
    fd_q31_to_q15(x, yf, BLK);
    arm_q31_to_q15(x, yc, BLK);
    for (unsigned i = 0U; i < BLK; i++) {
      double ref = clampd(x[i] / 65536.0, -32768.0, 32767.0);
      stats_add(&f, x[i], yf[i] - ref);
      stats_add(&c, x[i], yc[i] - ref);
    }
  }
  row(&f, "flexdsp", "10^5 blocks of 64");
  row(&c, "CMSIS-DSP", "10^5 blocks of 64");
}

static void fd_dot_rows(void) {
  ErrStats f, c, pf, pc;
  stats_init(&f, "dot q31, Q16.48 out", "lsb");
  stats_init(&c, "dot q31, Q16.48 out", "lsb");
  stats_init(&pf, "power q31, Q16.48 out", "lsb");
  stats_init(&pc, "power q31, Q16.48 out", "lsb");
  uint64_t st = 23U;
  q31_t a[BLK], bb[BLK];
  for (int b = 0; b < NBLK; b++) {
    fill_q31(&st, a, BLK);
    fill_q31(&st, bb, BLK);
    i128 s = 0, p = 0;
    for (unsigned i = 0U; i < BLK; i++) {
      s += (i128)a[i] * bb[i];
      p += (i128)a[i] * a[i];
    }
    q63_t rc, prc;
    arm_dot_prod_q31(a, bb, BLK, &rc);
    arm_power_q31(a, BLK, &prc);
    int64_t rf = fd_dot_q31(a, bb, BLK);
    uint64_t prf = fd_power_q31(a, BLK);
    stats_add(&f, b, (double)((i128)rf * 16384 - s) / 16384.0);
    stats_add(&c, b, (double)((i128)rc * 16384 - s) / 16384.0);
    stats_add(&pf, b, (double)((i128)prf * 16384 - p) / 16384.0);
    stats_add(&pc, b, (double)((i128)prc * 16384 - p) / 16384.0);
  }
  row(&f, "flexdsp", "10^5 blocks of 64");
  row(&c, "CMSIS-DSP", "10^5 blocks of 64");
  row(&pf, "flexdsp", "10^5 blocks of 64");
  row(&pc, "CMSIS-DSP", "10^5 blocks of 64");
}

static void fd_moment_rows(void) {
  ErrStats rf, rc, vf, vc, sf, sc;
  stats_init(&rf, "rms q15", "lsb");
  stats_init(&rc, "rms q15", "lsb");
  stats_init(&vf, "var q15", "lsb");
  stats_init(&vc, "var q15", "lsb");
  stats_init(&sf, "std q15", "lsb");
  stats_init(&sc, "std q15", "lsb");
  uint64_t st = 24U;
  q15_t x[BLK];
  for (int b = 0; b < NBLK; b++) {
    fill_q15(&st, x, BLK);
    unsigned sh = test_rng_u32(&st) % 8U; /* all amplitudes */
    double s1 = 0.0, s2 = 0.0;
    for (unsigned i = 0U; i < BLK; i++) {
      x[i] = (q15_t)(x[i] >> sh);
      s1 += x[i];
      s2 += (double)x[i] * x[i];
    }
    double rms = sqrt(s2 / BLK);
    double var = (BLK * s2 - s1 * s1) / ((double)BLK * (BLK - 1U)) / 32768.0;
    double sd = sqrt((BLK * s2 - s1 * s1) / ((double)BLK * (BLK - 1U)));
    q15_t c;
    arm_rms_q15(x, BLK, &c);
    stats_add(&rf, b, fd_rms_q15(x, BLK) - clampd(rms, 0.0, 32767.0));
    stats_add(&rc, b, c - clampd(rms, 0.0, 32767.0));
    arm_var_q15(x, BLK, &c);
    stats_add(&vf, b, fd_var_q15(x, BLK) - clampd(var, 0.0, 32767.0));
    stats_add(&vc, b, c - clampd(var, 0.0, 32767.0));
    arm_std_q15(x, BLK, &c);
    stats_add(&sf, b, fd_std_q15(x, BLK) - clampd(sd, 0.0, 32767.0));
    stats_add(&sc, b, c - clampd(sd, 0.0, 32767.0));
  }
  row(&rf, "flexdsp", "10^5 blocks of 64, all amplitudes");
  row(&rc, "CMSIS-DSP", "10^5 blocks of 64, all amplitudes");
  row(&vf, "flexdsp", "10^5 blocks of 64, all amplitudes");
  row(&vc, "CMSIS-DSP", "10^5 blocks of 64, all amplitudes");
  row(&sf, "flexdsp", "10^5 blocks of 64, all amplitudes");
  row(&sc, "CMSIS-DSP", "10^5 blocks of 64, all amplitudes");
}

static void fd_complex_rows(void) {
  ErrStats mf, mc, cf, cc;
  stats_init(&mf, "complex magnitude q15, UQ1.15 out", "lsb");
  stats_init(&mc, "complex magnitude q15, Q2.14 out", "lsb");
  stats_init(&cf, "complex multiply q15, q15 out", "lsb");
  stats_init(&cc, "complex multiply q15, Q3.13 out", "lsb");
  uint64_t st = 25U;
  fd_cq15 a[BLK], bb[BLK], yf[BLK];
  q15_t yc[2U * BLK];
  uint16_t m[BLK];
  for (int b = 0; b < NBLK; b++) {
    fill_q15(&st, (q15_t *)a, 2U * BLK);
    fill_q15(&st, (q15_t *)bb, 2U * BLK);
    fd_cmag_q15(a, m, BLK);
    arm_cmplx_mag_q15((const q15_t *)a, yc, BLK);
    for (unsigned i = 0U; i < BLK; i++) {
      double ref = sqrt((double)a[i].re * a[i].re + (double)a[i].im * a[i].im);
      stats_add(&mf, b, m[i] - ref);
      stats_add(&mc, b, yc[i] - ref / 2.0);
    }
    fd_cmul_q15(a, bb, yf, BLK);
    arm_cmplx_mult_cmplx_q15((const q15_t *)a, (const q15_t *)bb, yc, BLK);
    for (unsigned i = 0U; i < BLK; i++) {
      double re = ((double)a[i].re * bb[i].re - (double)a[i].im * bb[i].im);
      double im = ((double)a[i].re * bb[i].im + (double)a[i].im * bb[i].re);
      stats_add(&cf, b, yf[i].re - clampd(re / 32768.0, -32768.0, 32767.0));
      stats_add(&cf, b, yf[i].im - clampd(im / 32768.0, -32768.0, 32767.0));
      stats_add(&cc, b, yc[2U * i] - re / 131072.0);
      stats_add(&cc, b, yc[2U * i + 1U] - im / 131072.0);
    }
  }
  row(&mf, "flexdsp", "10^5 blocks of 64");
  row(&mc, "CMSIS-DSP", "10^5 blocks of 64");
  row(&cf, "flexdsp", "10^5 blocks of 64");
  row(&cc, "CMSIS-DSP", "10^5 blocks of 64");
}

static void fd_fir_rows(void) {
  enum { T = 32, N = 64, NB = 15625 }; /* 10^6 samples */
  ErrStats f15, c15, cf15, f31, c31, cf31;
  stats_init(&f15, "FIR q15, 32 taps", "lsb");
  stats_init(&c15, "FIR q15, 32 taps", "lsb");
  stats_init(&cf15, "FIR q15, 32 taps (fast)", "lsb");
  stats_init(&f31, "FIR q31, 32 taps", "lsb");
  stats_init(&c31, "FIR q31, 32 taps", "lsb");
  stats_init(&cf31, "FIR q31, 32 taps (fast)", "lsb");
  float hf[T];
  q15_t h15[T], r15[T];
  q31_t h31[T], r31[T];
  (void)fd_fir_design(hf, T, FD_LOWPASS, 0.1f, 0.0f, FD_WIN_HAMMING);
  (void)fd_fir_quantize_q15(hf, h15, T);
  (void)fd_fir_quantize_q31(hf, h31, T);
  for (int k = 0; k < T; k++) { /* CMSIS stores them time-reversed */
    r15[k] = h15[T - 1 - k];
    r31[k] = h31[T - 1 - k];
  }
  static q15_t s15[T - 1 + N], cs15[T + N], cfs15[T + N];
  static q31_t s31[T - 1 + N], cs31[T + N], cfs31[T + N];
  FD_FirQ15 a15;
  FD_FirQ31 a31;
  arm_fir_instance_q15 i15, if15;
  arm_fir_instance_q31 i31, if31;
  fd_fir_init_q15(&a15, h15, T, s15, T - 1 + N);
  fd_fir_init_q31(&a31, h31, T, s31, T - 1 + N);
  (void)arm_fir_init_q15(&i15, T, r15, cs15, N);
  (void)arm_fir_init_q15(&if15, T, r15, cfs15, N);
  arm_fir_init_q31(&i31, T, r31, cs31, N);
  arm_fir_init_q31(&if31, T, r31, cfs31, N);
  static q15_t hx15[T - 1 + N];
  static q31_t hx31[T - 1 + N];
  uint64_t st = 26U;
  for (int b = 0; b < NB; b++) {
    q15_t x15[N], y15[N], yc15[N], ycf15[N];
    q31_t x31[N], y31[N], yc31[N], ycf31[N];
    fill_q15(&st, x15, N);
    fill_q31(&st, x31, N);
    fd_fir_q15(&a15, x15, y15, N);
    arm_fir_q15(&i15, x15, yc15, N);
    arm_fir_fast_q15(&if15, x15, ycf15, N);
    fd_fir_q31(&a31, x31, y31, N);
    arm_fir_q31(&i31, x31, yc31, N);
    arm_fir_fast_q31(&if31, x31, ycf31, N);
    memmove(hx15, hx15 + N, (T - 1) * sizeof hx15[0]);
    memmove(hx31, hx31 + N, (T - 1) * sizeof hx31[0]);
    memcpy(hx15 + T - 1, x15, sizeof x15);
    memcpy(hx31 + T - 1, x31, sizeof x31);
    for (int i = 0; i < N; i++) {
      i128 s = 0, S = 0;
      for (int k = 0; k < T; k++) {
        s += (i128)h15[k] * hx15[i + T - 1 - k];
        S += (i128)h31[k] * hx31[i + T - 1 - k];
      }
      double r = clampd((double)s / 32768.0, -32768.0, 32767.0);
      double R = clampd((double)S / 2147483648.0, -2147483648.0, 2147483647.0);
      stats_add(&f15, i, y15[i] - r);
      stats_add(&c15, i, yc15[i] - r);
      stats_add(&cf15, i, ycf15[i] - r);
      stats_add(&f31, i, y31[i] - R);
      stats_add(&c31, i, yc31[i] - R);
      stats_add(&cf31, i, ycf31[i] - R);
    }
  }
  row(&f15, "flexdsp", "10^6 random samples, Hamming lowpass");
  row(&c15, "CMSIS-DSP", "10^6 random samples, Hamming lowpass");
  row(&cf15, "CMSIS-DSP", "10^6 random samples, Hamming lowpass");
  row(&f31, "flexdsp", "10^6 random samples, Hamming lowpass");
  row(&c31, "CMSIS-DSP", "10^6 random samples, Hamming lowpass");
  row(&cf31, "CMSIS-DSP", "10^6 random samples, Hamming lowpass");
}

/* in ulp of the exact cascade (no rounding), Butterworth order 8 */
static void fd_biquad_f32_rows(void) {
  __extension__ typedef __float128 f128;
  enum { S = 4, N = 1000000 };
  static const float fcs[2] = {0.1f, 0.01f};
  for (int d = 0; d < 2; d++) {
    ErrStats f, c;
    char name[48];
    snprintf(name, sizeof name, "biquad f32, Butterworth 8, fc %g",
             (double)fcs[d]);
    stats_init(&f, name, "ulp");
    stats_init(&c, name, "ulp");
    FD_BiquadDesign s[S];
    (void)fd_biquad_butter(s, 2U * S, FD_LOWPASS, fcs[d]);
    float cf[5 * S];
    for (int k = 0; k < S; k++) {
      cf[5 * k] = s[k].b0;
      cf[5 * k + 1] = s[k].b1;
      cf[5 * k + 2] = s[k].b2;
      cf[5 * k + 3] = 2.0f - s[k].d1;
      cf[5 * k + 4] = s[k].d2 - 1.0f;
    }
    static int32_t cu[10 * S], st[FD_BIQUAD_F32_STATE_LEN(S)];
    static float cs[2 * S];
    FD_BiquadF32 a;
    arm_biquad_cascade_df2T_instance_f32 ci;
    fd_biquad_init_f32(&a, cf, cu, S, st);
    arm_biquad_cascade_df2T_init_f32(&ci, S, cf, cs);
    f128 h[S + 1][2];
    memset(h, 0, sizeof h);
    uint64_t rng = 31U;
    for (int i = 0; i < N; i++) {
      float x = (float)(int32_t)test_rng_u32(&rng) * 0x1p-31f, y, yc;
      fd_biquad_f32(&a, &x, &y, 1U);
      arm_biquad_cascade_df2T_f32(&ci, &x, &yc, 1U);
      f128 v = (f128)x;
      for (int k = 0; k < S; k++) {
        const float *q = cf + 5 * k;
        f128 o = (f128)q[0] * v + (f128)q[1] * h[k][0] + (f128)q[2] * h[k][1] +
                 (f128)q[3] * h[k + 1][0] + (f128)q[4] * h[k + 1][1];
        h[k][1] = h[k][0];
        h[k][0] = v;
        v = o;
      }
      h[S][1] = h[S][0];
      h[S][0] = v;
      stats_add(&f, (double)v, ulp_err_f32(y, (double)v));
      stats_add(&c, (double)v, ulp_err_f32(yc, (double)v));
    }
    row(&f, "flexdsp", "10^6 samples of white noise");
    row(&c, "CMSIS-DSP", "10^6 samples of white noise (DF2T)");
  }
}

/* in ulp of the exact sum; bursts 42 dB (2^7) or 120 dB apart */
static void fd_fir_f32_rows(void) {
  __extension__ typedef __float128 f128;
  enum { T = 32, N = 64, NB = 15625 }; /* 10^6 samples */
  static const int drop[3] = {0, 7, 20};
  static const char *const what[3] = {
      "10^6 samples of white noise, Hamming lowpass",
      "the same in 300-sample bursts 42 dB apart",
      "the same in 300-sample bursts 120 dB apart"};
  float hf[T], rf[T];
  (void)fd_fir_design(hf, T, FD_LOWPASS, 0.1f, 0.0f, FD_WIN_HAMMING);
  for (int k = 0; k < T; k++) {
    rf[k] = hf[T - 1 - k];
  }
  for (int s = 0; s < 3; s++) {
    ErrStats f, c;
    stats_init(&f, "FIR f32, 32 taps", "ulp");
    stats_init(&c, "FIR f32, 32 taps", "ulp");
    static fm_q31 hq[T], st[T - 1 + N];
    static float xs[T - 1 + N], cs[T - 1 + N], hx[T - 1 + N];
    FD_FirF32 a;
    arm_fir_instance_f32 ci;
    fd_fir_init_f32(&a, hf, hq, T, xs, st, T - 1 + N);
    arm_fir_init_f32(&ci, T, rf, cs, N);
    memset(hx, 0, sizeof hx);
    uint64_t rng = 27U;
    for (int b = 0; b < NB; b++) {
      float x[N], y[N], yc[N];
      for (int i = 0; i < N; i++) {
        int k = ((b * N + i) / 300) % 2 != 0 ? -drop[s] : 0;
        x[i] = ldexpf((float)(int32_t)test_rng_u32(&rng) * 0x1p-31f, k);
      }
      fd_fir_f32(&a, x, y, N);
      arm_fir_f32(&ci, x, yc, N);
      memmove(hx, hx + N, (T - 1) * sizeof hx[0]);
      memcpy(hx + T - 1, x, sizeof x);
      for (int i = 0; i < N; i++) {
        f128 e = 0;
        for (int k = 0; k < T; k++) {
          e += (f128)((double)hf[k] * (double)hx[i + T - 1 - k]);
        }
        double ref = (double)e; /* exact: within 2^-53, far below an ulp */
        stats_add(&f, ref, ulp_err_f32(y[i], ref));
        stats_add(&c, ref, ulp_err_f32(yc[i], ref));
      }
    }
    row(&f, "flexdsp", what[s]);
    row(&c, "CMSIS-DSP", what[s]);
  }
}

/* 64-value sums against the exact ones, in ulp; values 2^-10 to 2^10 */
static void fd_sums_f32_rows(void) {
  __extension__ typedef __float128 f128;
  enum { N = 64, NB = 100000 };
  ErrStats st[9];
  static const char *const name[5] = {"dot f32, 64", "power f32, 64",
                                      "sum f32, 64", "mean f32, 64",
                                      "rms f32, 64"};
  for (int k = 0; k < 9; k++) {
    stats_init(&st[k], name[k < 5 ? k : (k == 5 ? 0 : (k == 6 ? 1 : k - 4))],
               "ulp");
  }
  uint64_t rng = 64U;
  for (int t = 0; t < NB; t++) {
    float a[N], b[N];
    f128 d = 0, p = 0, s = 0;
    for (int i = 0; i < N; i++) {
      a[i] = ldexpf((float)(int32_t)test_rng_u32(&rng) * 0x1p-31f,
                    (int)(test_rng_u32(&rng) % 21U) - 10);
      b[i] = ldexpf((float)(int32_t)test_rng_u32(&rng) * 0x1p-31f,
                    (int)(test_rng_u32(&rng) % 21U) - 10);
      d += (f128)((double)a[i] * (double)b[i]);
      p += (f128)((double)a[i] * (double)a[i]);
      s += (f128)a[i];
    }
    double ref[5] = {(double)d, (double)p, (double)s, (double)(s / N),
                     sqrt((double)(p / N))};
    float got[9];
    got[0] = fd_dot_f32(a, b, N);
    got[1] = fd_power_f32(a, N);
    got[2] = fd_sum_f32(a, N);
    got[3] = fd_mean_f32(a, N);
    got[4] = fd_rms_f32(a, N);
    arm_dot_prod_f32(a, b, N, &got[5]);
    arm_power_f32(a, N, &got[6]);
    arm_mean_f32(a, N, &got[7]);
    arm_rms_f32(a, N, &got[8]);
    for (int k = 0; k < 9; k++) {
      int r = k < 5 ? k : (k == 5 ? 0 : (k == 6 ? 1 : k - 4));
      stats_add(&st[k], ref[r], ulp_err_f32(got[k], ref[r]));
    }
  }
  static const char *const in = "10^5 blocks, values 2^-10 to 2^10";
  row(&st[0], "flexdsp", in);
  row(&st[5], "CMSIS-DSP", in);
  row(&st[1], "flexdsp", in);
  row(&st[6], "CMSIS-DSP", in);
  row(&st[2], "flexdsp", in);
  row(&st[3], "flexdsp", in);
  row(&st[7], "CMSIS-DSP", in);
  row(&st[4], "flexdsp", in);
  row(&st[8], "CMSIS-DSP", in);
}

/* 64 x 64 against the exact sums: a full scale, b with sum |b| < 2 (no
 * output saturates); correlation over all 127 lags */
static void fd_conv_rows(void) {
  enum { N = 64, NB = 4000 };
  ErrStats f15, c15, cf15, f31, c31, r15, rc15;
  stats_init(&f15, "conv q15, 64 x 64", "lsb");
  stats_init(&c15, "conv q15, 64 x 64", "lsb");
  stats_init(&cf15, "conv q15, 64 x 64 (fast)", "lsb");
  stats_init(&f31, "conv q31, 64 x 64", "lsb");
  stats_init(&c31, "conv q31, 64 x 64", "lsb");
  stats_init(&r15, "correlate q15, 64 x 64", "lsb");
  stats_init(&rc15, "correlate q15, 64 x 64", "lsb");
  uint64_t st = 61U;
  for (int b = 0; b < NB; b++) {
    q15_t a[N], h[N], y[2 * N], yc[2 * N], ycf[2 * N];
    q31_t a31[N], h31[N], y31[2 * N], yc31[2 * N];
    fill_q15(&st, a, N);
    fill_q31(&st, a31, N);
    for (int i = 0; i < N; i++) {
      h[i] = (q15_t)((int32_t)(test_rng_u32(&st) >> 16) % 1000);
      h31[i] = (q31_t)((int32_t)test_rng_u32(&st) / 70);
    }
    fd_conv_q15(a, N, h, N, 0U, y);
    arm_conv_q15(a, N, h, N, yc);
    arm_conv_fast_q15(a, N, h, N, ycf);
    fd_conv_q31(a31, N, h31, N, 0U, y31);
    arm_conv_q31(a31, N, h31, N, yc31);
    for (int k = 0; k < 2 * N - 1; k++) {
      i128 s = 0, S = 0;
      for (int i = 0; i < N; i++) {
        if (k - i >= 0 && k - i < N) {
          s += (i128)a[i] * h[k - i];
          S += (i128)a31[i] * h31[k - i];
        }
      }
      double r = (double)s / 32768.0, R = (double)S / 2147483648.0;
      stats_add(&f15, k, y[k] - r);
      stats_add(&c15, k, yc[k] - r);
      stats_add(&cf15, k, ycf[k] - r);
      stats_add(&f31, k, y31[k] - R);
      stats_add(&c31, k, yc31[k] - R);
    }
    /* CMSIS-DSP: lag -(N - 1) first, as fd_corr from lag0 = 1 - N */
    fd_corr_q15(a, N, h, N, 1 - N, 2 * N - 1, 0U, y);
    arm_correlate_q15(a, N, h, N, yc);
    for (int l = 1 - N; l < N; l++) {
      i128 s = 0;
      for (int j = 0; j < N; j++) {
        if (j + l >= 0 && j + l < N) {
          s += (i128)a[j + l] * h[j];
        }
      }
      double r = (double)s / 32768.0;
      stats_add(&r15, l, y[l + N - 1] - r);
      stats_add(&rc15, l, yc[l + N - 1] - r);
    }
  }
  row(&f15, "flexdsp", "4000 pairs: full scale, sum abs(b) < 2");
  row(&c15, "CMSIS-DSP", "4000 pairs: full scale, sum abs(b) < 2");
  row(&cf15, "CMSIS-DSP", "4000 pairs: full scale, sum abs(b) < 2");
  row(&f31, "flexdsp", "4000 pairs: full scale, sum abs(b) < 2");
  row(&c31, "CMSIS-DSP", "4000 pairs: full scale, sum abs(b) < 2");
  row(&r15, "flexdsp", "4000 pairs, all 127 lags");
  row(&rc15, "CMSIS-DSP", "4000 pairs, all 127 lags");
}

/* 64 x 64 floats against the exact sums, in ulp: b white noise, a's second
 * half 0, 42 or 120 dB below its first */
static void fd_conv_f32_rows(void) {
  __extension__ typedef __float128 f128;
  enum { N = 64, NB = 4000 };
  static const int drop[3] = {0, 7, 20};
  static const char *const what[3] = {
      "4000 pairs of white noise", "the same, a's second half 42 dB down",
      "the same, a's second half 120 dB down"};
  for (int s = 0; s < 3; s++) {
    ErrStats f, c, fr, cr;
    stats_init(&f, "conv f32, 64 x 64", "ulp");
    stats_init(&c, "conv f32, 64 x 64", "ulp");
    stats_init(&fr, "correlate f32, 64 x 64", "ulp");
    stats_init(&cr, "correlate f32, 64 x 64", "ulp");
    uint64_t rng = 62U;
    for (int t = 0; t < NB; t++) {
      float a[N], b[N], y[2 * N], yc[2 * N];
      static fm_q31 w[2 * N];
      for (int i = 0; i < N; i++) {
        a[i] = ldexpf((float)(int32_t)test_rng_u32(&rng) * 0x1p-31f,
                      i < N / 2 ? 0 : -drop[s]);
        b[i] = (float)(int32_t)test_rng_u32(&rng) * 0x1p-31f;
      }
      fd_conv_f32(a, N, b, N, y, w);
      arm_conv_f32(a, N, b, N, yc);
      for (int k = 0; k < 2 * N - 1; k++) {
        f128 e = 0;
        for (int i = 0; i < N; i++) {
          if (k - i >= 0 && k - i < N) {
            e += (f128)((double)a[i] * (double)b[k - i]);
          }
        }
        double ref = (double)e;
        stats_add(&f, ref, ulp_err_f32(y[k], ref));
        stats_add(&c, ref, ulp_err_f32(yc[k], ref));
      }
      /* CMSIS-DSP: lag -(N - 1) first, as fd_corr from lag0 = 1 - N */
      fd_corr_f32(a, N, b, N, 1 - N, 2 * N - 1, y, w);
      arm_correlate_f32(a, N, b, N, yc);
      for (int l = 1 - N; l < N; l++) {
        f128 e = 0;
        for (int j = 0; j < N; j++) {
          if (j + l >= 0 && j + l < N) {
            e += (f128)((double)a[j + l] * (double)b[j]);
          }
        }
        double ref = (double)e;
        stats_add(&fr, ref, ulp_err_f32(y[l + N - 1], ref));
        stats_add(&cr, ref, ulp_err_f32(yc[l + N - 1], ref));
      }
    }
    row(&f, "flexdsp", what[s]);
    row(&c, "CMSIS-DSP", what[s]);
    row(&fr, "flexdsp", what[s]);
    row(&cr, "CMSIS-DSP", what[s]);
  }
}

/* order-10 predictors of AR data (coefficients under 1) against a double
 * recursion on the same q31 autocorrelation */
static void fd_levinson_rows(void) {
  enum { P = 10, NS = 1024 };
  ErrStats f, c;
  stats_init(&f, "Levinson q31, order 10", "lsb");
  stats_init(&c, "Levinson q31, order 10", "lsb");
  uint64_t st = 71U;
  for (int trial = 0; trial < 2000; trial++) {
    static q15_t x[NS];
    double s1 = 0.0, s2 = 0.0;
    double rho = 0.3 + 0.4 * (double)(test_rng_u32(&st) % 1000U) / 1000.0;
    double th = 3.14159 * (double)(test_rng_u32(&st) % 1000U) / 1000.0;
    for (int i = 0; i < NS; i++) {
      double v = (double)((int32_t)(test_rng_u32(&st) >> 20) - 2048) +
                 2.0 * rho * cos(th) * s1 - rho * rho * s2;
      s2 = s1;
      s1 = v;
      x[i] = (q15_t)clampd(v * 4.0, -32768.0, 32767.0);
    }
    q31_t r[P + 1], a[P], k[P], ca[P], cerr, err;
    (void)fd_autocorr_q15(x, NS, r, P + 1);
    double rd[P + 1], ad[P], tmp[P], e = 1.0;
    for (int i = 0; i <= P; i++) {
      rd[i] = (double)r[i] / 2147483648.0;
    }
    e = rd[0];
    for (int i = 1; i <= P; i++) {
      double acc = rd[i];
      for (int j = 1; j < i; j++) {
        acc -= ad[j - 1] * rd[i - j];
      }
      double ki = acc / e;
      for (int j = 1; j < i; j++) {
        tmp[j - 1] = ad[j - 1] - ki * ad[i - j - 1];
      }
      memcpy(ad, tmp, (size_t)(i - 1) * sizeof ad[0]);
      ad[i - 1] = ki;
      e *= 1.0 - ki * ki;
    }
    if (fd_levinson_q31(r, P, 0U, a, k, &err) != FD_OK) {
      continue;
    }
    arm_levinson_durbin_q31(r, ca, &cerr, P);
    for (int i = 0; i < P; i++) {
      if (fabs(ad[i]) >= 0.999) {
        break;
      }
      stats_add(&f, i, (double)a[i] - ad[i] * 2147483648.0);
      stats_add(&c, i, (double)ca[i] - ad[i] * 2147483648.0);
    }
  }
  row(&f, "flexdsp", "2000 AR(2) blocks of 1024 (poles 0.3-0.7)");
  row(&c, "CMSIS-DSP", "2000 AR(2) blocks of 1024 (poles 0.3-0.7)");
}

/* identify a 16-tap system from noise, 60 dB below it in d: the weights' error
 * against the system after each stretch, relative to its norm */
static void fd_lms_rows(void) {
  enum { T = 16, NS = 60000 };
  static double h[T];
  static q15_t x[NS], d[NS], y[64], e[64], st15[T + 64], cw15[T],
      cs15[T + 64 - 1], cy[64], ce[64];
  static q31_t x31[NS], d31[NS], y31[64], e31[64], st31[T + 64], cw31[T],
      cs31[T + 64 - 1], cy31[64], ce31[64];
  static int32_t w15[T], w31[T];
  uint64_t st = 81U;
  double hn = 0.0;
  for (int k = 0; k < T; k++) {
    h[k] = 0.5 * exp(-0.25 * k) * cos(0.9 * k);
    hn += h[k] * h[k];
  }
  for (int i = 0; i < NS; i++) {
    double v = (double)((int32_t)(test_rng_u32(&st) >> 16) - 32768) / 2.0;
    x[i] = (q15_t)v;
    x31[i] = (q31_t)(v * 65536.0);
  }
  double wd[T] = {0};
  for (int i = 0; i < NS; i++) {
    double s = 0.0;
    for (int k = 0; k < T && k <= i; k++) {
      s += h[k] * x[i - k];
    }
    s += 0.001 * ((double)((int32_t)(test_rng_u32(&st) >> 16) - 32768) / 2.0);
    d[i] = (q15_t)clampd(s, -32768.0, 32767.0);
    d31[i] = (q31_t)clampd(s * 65536.0, -2147483648.0, 2147483647.0);
  }
  FD_LmsQ15 f15;
  FD_LmsQ31 f31;
  arm_lms_instance_q15 c15;
  arm_lms_instance_q31 c31;
  const q15_t mu15 = 32; /* 2^-10 */
  const q31_t mu31 = 1 << 21;
  fd_lms_init_q15(&f15, w15, T, st15, T + 64, mu15, FD_LMS_PLAIN);
  fd_lms_init_q31(&f31, w31, T, st31, T + 64, mu31, FD_LMS_PLAIN);
  memset(cw15, 0, sizeof cw15);
  memset(cw31, 0, sizeof cw31);
  arm_lms_init_q15(&c15, T, cw15, cs15, mu15, 64, 0);
  arm_lms_init_q31(&c31, T, cw31, cs31, mu31, 64, 0);
  printf("\nLMS, 16 taps, system identification with noise 60 dB down, mu = "
         "2^-10:\nweight error against the system, dB below its norm (a "
         "double LMS on the same\ndata alongside).\n\n"
         "| samples | flexdsp q15 | CMSIS-DSP q15 | flexdsp q31 | CMSIS-DSP "
         "q31 | double |\n|--:|--:|--:|--:|--:|--:|\n");
  for (int i = 0; i < NS; i += 64) {
    fd_lms_q15(&f15, x + i, d + i, y, e, 64);
    arm_lms_q15(&c15, x + i, d + i, cy, ce, 64);
    fd_lms_q31(&f31, x31 + i, d31 + i, y31, e31, 64);
    arm_lms_q31(&c31, x31 + i, d31 + i, cy31, ce31, 64);
    for (int j = i; j < i + 64; j++) {
      double s = 0.0;
      for (int k = 0; k < T && k <= j; k++) {
        s += wd[k] * x[j - k];
      }
      double err = d[j] - s, m = 1.0 / 1024.0 / 1073741824.0;
      for (int k = 0; k < T && k <= j; k++) {
        wd[k] += m * err * x[j - k];
      }
    }
    int n = i + 64;
    if (n == 2048 || n == 8192 || n == 32768 || n == 59968) {
      fm_q15 hq[T];
      fm_q31 hq31[T];
      fd_lms_coefs_q15(&f15, hq);
      fd_lms_coefs_q31(&f31, hq31);
      double ef = 0, ec = 0, ef31 = 0, ec31 = 0, ed = 0;
      for (int k = 0; k < T; k++) {
        /* CMSIS keeps h[0] at the oldest end */
        double c = (double)cw15[T - 1 - k] / 32768.0;
        double c31v = (double)cw31[T - 1 - k] / 2147483648.0;
        ef += pow(hq[k] / 32768.0 - h[k], 2);
        ec += pow(c - h[k], 2);
        ef31 += pow(hq31[k] / 2147483648.0 - h[k], 2);
        ec31 += pow(c31v - h[k], 2);
        ed += pow(wd[k] - h[k], 2);
      }
      printf("| %d | %.1f | %.1f | %.1f | %.1f | %.1f |\n", n,
             10 * log10(hn / ef), 10 * log10(hn / ec), 10 * log10(hn / ef31),
             10 * log10(hn / ec31), 10 * log10(hn / ed));
    }
  }
}

/* correlation through q15 FFTs against the exact sums: SNR over all lags */
static void fd_corr_fft_rows(void) {
  enum { N = 256, M = 512 };
  static fm_q15 fa[M] __attribute__((aligned(4))),
      fb[M] __attribute__((aligned(4)));
  static q15_t a[N], b[N];
  uint64_t st = 91U;
  double sig = 0.0, err = 0.0, worst = 1e9;
  for (int t = 0; t < 200; t++) {
    fill_q15(&st, a, N);
    fill_q15(&st, b, N);
    memset(fa, 0, sizeof fa);
    memset(fb, 0, sizeof fb);
    memcpy(fa, a, sizeof a);
    memcpy(fb, b, sizeof b);
    int32_t ex = fd_corr_fft_q15(fa, fb, M);
    double bs = 0.0, be = 0.0;
    for (int l = 1 - N; l < N; l++) {
      i128 s = 0;
      for (int j = 0; j < N; j++) {
        if (j + l >= 0 && j + l < N) {
          s += (i128)a[j + l] * b[j];
        }
      }
      double r = (double)s / 1073741824.0;
      double g = ldexp((double)fa[l < 0 ? M + l : l], ex - 15);
      bs += r * r;
      be += (g - r) * (g - r);
    }
    sig += bs;
    err += be;
    worst = fmin(worst, 10 * log10(bs / be));
  }
  printf("\nCorrelation through q15 FFTs, against the exact sums (fd_corr and "
         "fd_conv\nare exact).\n\n"
         "| function | impl | inputs | SNR dB | worst pair dB |\n"
         "|---|---|---|--:|--:|\n"
         "| correlate q15 through FFT, 256 x 256 in 512 | flexdsp | 200 pairs "
         "of full-scale noise, all 511 lags | %.1f | %.1f |\n",
         10 * log10(sig / err), worst);
}

/* 3 / 2, 24 taps, 10^6 half-scale inputs against exact sums; CMSIS-DSP
 * interpolates by 3 and keeps every second (its q31 one wraps at full scale) */
static void fd_resample_rows(void) {
  enum { T = 24, N = 64, NB = 15625, L = 3, M = 2 };
  ErrStats f15, c15, f31, c31, h15, hi15;
  stats_init(&f15, "resample q15 3/2, 24 taps", "lsb");
  stats_init(&c15, "resample q15 3/2, 24 taps", "lsb");
  stats_init(&f31, "resample q31 3/2, 24 taps", "lsb");
  stats_init(&c31, "resample q31 3/2, 24 taps", "lsb");
  stats_init(&h15, "half-band decimate q15, 31 taps", "lsb");
  stats_init(&hi15, "half-band interpolate q15, 31 taps", "lsb");
  float hf[T];
  q15_t h15q[T], r15[T];
  q31_t h31q[T], r31[T];
  (void)fd_resample_design(hf, T, L, M, 0.9f, FD_WIN_HAMMING);
  (void)fd_fir_quantize_q15(hf, h15q, T);
  (void)fd_fir_quantize_q31(hf, h31q, T);
  for (int k = 0; k < T; k++) { /* CMSIS stores them time-reversed */
    r15[k] = h15q[T - 1 - k];
    r31[k] = h31q[T - 1 - k];
  }
  static q15_t s15[T / L - 1 + N], cs15[T / L - 1 + N];
  static q31_t s31[T / L - 1 + N], cs31[T / L - 1 + N];
  FD_ResampleQ15 a15;
  FD_ResampleQ31 a31;
  arm_fir_interpolate_instance_q15 i15;
  arm_fir_interpolate_instance_q31 i31;
  fd_resample_init_q15(&a15, h15q, T, L, M, s15, T / L - 1 + N);
  fd_resample_init_q31(&a31, h31q, T, L, M, s31, T / L - 1 + N);
  (void)arm_fir_interpolate_init_q15(&i15, L, T, r15, cs15, N);
  (void)arm_fir_interpolate_init_q31(&i31, L, T, r31, cs31, N);
  float hbf[16];
  q15_t hb[16];
  (void)fd_halfband_design(hbf, 8U, FD_WIN_BLACKMAN);
  (void)fd_fir_quantize_q15(hbf, hb, 16U);
  static q15_t hs[FD_HALFBAND_DECIM_STATE_LEN(8U, N)],
      his[FD_HALFBAND_INTERP_STATE_LEN(8U, N)];
  FD_HalfbandDecimQ15 hd;
  FD_HalfbandInterpQ15 hp;
  fd_halfband_decim_init_q15(&hd, hb, 8U, hs,
                             FD_HALFBAND_DECIM_STATE_LEN(8U, N));
  fd_halfband_interp_init_q15(&hp, hb, 8U, his,
                              FD_HALFBAND_INTERP_STATE_LEN(8U, N));
  static q15_t x15[NB * N];
  static q31_t x31[NB * N];
  uint64_t st = 33U;
  fill_q15(&st, x15, NB * N);
  fill_q31(&st, x31, NB * N);
  for (int i = 0; i < NB * N; i++) { /* half scale: no output saturates */
    x15[i] = (q15_t)(x15[i] / 2);
    x31[i] = x31[i] / 2;
  }
  uint64_t j15 = 0U, j31 = 0U, jh = 0U; /* the next output's index */
  for (int b = 0; b < NB; b++) {
    q15_t y15[2 * N], yc15[L * N], yh[N], yi[2 * N];
    q31_t y31[2 * N], yc31[L * N];
    const q15_t *xb15 = x15 + b * N;
    const q31_t *xb31 = x31 + b * N;
    uint32_t n15 = fd_resample_q15(&a15, xb15, y15, N);
    uint32_t n31 = fd_resample_q31(&a31, xb31, y31, N);
    arm_fir_interpolate_q15(&i15, xb15, yc15, N);
    arm_fir_interpolate_q31(&i31, xb31, yc31, N);
    uint32_t nh = fd_halfband_decim_q15(&hd, xb15, yh, N);
    fd_halfband_interp_q15(&hp, xb15, yi, N);
    for (uint32_t k = 0U; k < n15; k++, j15++) {
      uint64_t p = j15 * M, i = p / L, br = p % L;
      i128 s = 0;
      for (uint64_t t = 0U; br + t * L < T && t <= i; t++) {
        s += (i128)h15q[br + t * L] * x15[i - t];
      }
      double r = clampd((double)s / 32768.0, -32768.0, 32767.0);
      stats_add(&f15, (int)k, y15[k] - r);
      /* CMSIS's output for the same index: p - L b N within this block */
      stats_add(&c15, (int)k, yc15[p - (uint64_t)L * (uint64_t)b * N] - r);
    }
    for (uint32_t k = 0U; k < n31; k++, j31++) {
      uint64_t p = j31 * M, i = p / L, br = p % L;
      i128 S = 0;
      for (uint64_t t = 0U; br + t * L < T && t <= i; t++) {
        S += (i128)h31q[br + t * L] * x31[i - t];
      }
      double R = clampd((double)S / 2147483648.0, -2147483648.0, 2147483647.0);
      stats_add(&f31, (int)k, y31[k] - R);
      stats_add(&c31, (int)k, yc31[p - (uint64_t)L * (uint64_t)b * N] - R);
    }
    for (uint32_t k = 0U; k < nh; k++, jh++) {
      uint64_t t = 2U * jh + 1U; /* the newest input */
      i128 s = t >= 15U ? (i128)x15[t - 15U] * 16384 : 0;
      for (uint64_t q = 0U; q < 16U && 2U * q <= t; q++) {
        s += (i128)hb[q] * x15[t - 2U * q];
      }
      stats_add(&h15, (int)k,
                yh[k] - clampd((double)s / 32768.0, -32768.0, 32767.0));
    }
    for (int k = 0; k < N; k++) {
      uint64_t t = (uint64_t)(b * N + k);
      i128 s = 0;
      for (uint64_t q = 0U; q < 16U && q <= t; q++) {
        s += (i128)hb[q] * x15[t - q];
      }
      stats_add(&hi15, k,
                yi[2 * k] - clampd((double)s / 16384.0, -32768.0, 32767.0));
    }
  }
  row(&f15, "flexdsp", "10^6 half-scale inputs, Hamming lowpass");
  row(&c15, "CMSIS-DSP",
      "10^6 half-scale inputs, interpolate by 3, keep 1 in 2");
  row(&f31, "flexdsp", "10^6 half-scale inputs, Hamming lowpass");
  row(&c31, "CMSIS-DSP",
      "10^6 half-scale inputs, interpolate by 3, keep 1 in 2");
  row(&h15, "flexdsp", "10^6 half-scale inputs, Blackman");
  row(&hi15, "flexdsp", "10^6 half-scale inputs, Blackman (odd outputs exact)");
}

/* 4th-order Butterworth lowpass, 10^6 samples of uniform noise at half scale,
 * against the same quantised coefficients in double */
static void fd_biquad_rows(float fc, const char *label, int q15_rows) {
  enum { NS = 2, N = 64, NB = 15625 };
  static char names[7][64];
  ErrStats e[7];
  const char *impl[7] = {"flexdsp",         "flexdsp error feedback",
                         "CMSIS-DSP",       "CMSIS-DSP fast",
                         "CMSIS-DSP 32x64", "flexdsp",
                         "CMSIS-DSP"};
  for (int i = 0; i < 7; i++) {
    snprintf(names[i], sizeof names[i], "biquad %s, %s", i < 5 ? "q31" : "q15",
             label);
    stats_init(&e[i], names[i], "lsb");
  }
  FD_BiquadDesign d[NS];
  fm_q31 c31[5 * NS];
  fm_q15 c15[5 * NS];
  q15_t cc15[6 * NS];
  uint32_t sh31, sh15;
  (void)fd_biquad_butter(d, 2U * NS, FD_LOWPASS, fc);
  (void)fd_biquad_quantize_q31(d, NS, c31, &sh31);
  (void)fd_biquad_quantize_q15(d, NS, c15, &sh15);
  for (int k = 0; k < NS; k++) {
    const fm_q15 *c = c15 + 5 * k;
    q15_t t[6] = {c[0], 0, c[1], c[2], c[3], c[4]};
    memcpy(cc15 + 6 * k, t, sizeof t);
  }
  static fm_q31 s0[FD_BIQUAD_STATE_LEN(NS)], s1[FD_BIQUAD_STATE_LEN(NS)];
  static fm_q15 s5[FD_BIQUAD_STATE_LEN(NS)];
  static q31_t cs31[4 * NS], cfs31[4 * NS];
  static q63_t cs64[4 * NS];
  static q15_t cs15[4 * NS];
  FD_BiquadQ31 f0, f1;
  FD_BiquadQ15 f5;
  arm_biquad_casd_df1_inst_q31 i31, if31;
  arm_biquad_cas_df1_32x64_ins_q31 i64;
  arm_biquad_casd_df1_inst_q15 i15;
  fd_biquad_init_q31(&f0, c31, NS, sh31, s0);
  fd_biquad_init_ef_q31(&f1, c31, NS, sh31, s1);
  fd_biquad_init_q15(&f5, c15, NS, sh15, s5);
  memset(cs31, 0, sizeof cs31);
  memset(cfs31, 0, sizeof cfs31);
  memset(cs64, 0, sizeof cs64);
  memset(cs15, 0, sizeof cs15);
  arm_biquad_cascade_df1_init_q31(&i31, NS, c31, cs31, 1);
  arm_biquad_cascade_df1_init_q31(&if31, NS, c31, cfs31, 1);
  arm_biquad_cas_df1_32x64_init_q31(&i64, NS, c31, cs64, 1);
  arm_biquad_cascade_df1_init_q15(&i15, NS, cc15, cs15, 1);
  double h31[4 * NS] = {0}, h15[4 * NS] = {0}, cf31[5 * NS], cf15[5 * NS];
  for (int i = 0; i < 5 * NS; i++) {
    cf31[i] = c31[i] / 1073741824.0;
    cf15[i] = c15[i] / 16384.0;
  }
  uint64_t st = 27U;
  for (int b = 0; b < NB; b++) {
    q31_t x[N], y[5][N];
    q15_t x15[N], y15[2][N];
    for (int i = 0; i < N; i++) {
      x[i] = (q31_t)test_rng_u32(&st) >> 1;
      x15[i] = (q15_t)(x[i] >> 16);
    }
    fd_biquad_q31(&f0, x, y[0], N);
    fd_biquad_q31(&f1, x, y[1], N);
    arm_biquad_cascade_df1_q31(&i31, x, y[2], N);
    arm_biquad_cascade_df1_fast_q31(&if31, x, y[3], N);
    arm_biquad_cas_df1_32x64_q31(&i64, x, y[4], N);
    fd_biquad_q15(&f5, x15, y15[0], N);
    arm_biquad_cascade_df1_q15(&i15, x15, y15[1], N);
    for (int i = 0; i < N; i++) {
      double v = x[i], w = x15[i];
      for (int k = 0; k < NS; k++) {
        const double *q = cf31 + 5 * k, *r = cf15 + 5 * k;
        double *g = h31 + 4 * k, *u = h15 + 4 * k;
        double o =
            q[0] * v + q[1] * g[0] + q[2] * g[1] + q[3] * g[2] + q[4] * g[3];
        double p =
            r[0] * w + r[1] * u[0] + r[2] * u[1] + r[3] * u[2] + r[4] * u[3];
        g[1] = g[0], g[0] = v, g[3] = g[2], g[2] = o, v = o;
        u[1] = u[0], u[0] = w, u[3] = u[2], u[2] = p, w = p;
      }
      if (b > 10) { /* past the start-up */
        for (int j = 0; j < 5; j++) {
          stats_add(&e[j], i, y[j][i] - v);
        }
        stats_add(&e[5], i, y15[0][i] - w);
        stats_add(&e[6], i, y15[1][i] - w);
      }
    }
  }
  for (int i = 0; i < (q15_rows ? 7 : 5); i++) {
    row(&e[i], impl[i], "10^6 samples of half-scale noise");
  }
}

/* ---- transforms: error energy and the peak error, both against the
 * largest bin, as the output formats differ (block exponent vs X / n) ---- */

typedef struct {
  double sig, err, peak, worst; /* sums of squares; largest |X|, |error| */
} FftErr;

static void fft_add(FftErr *e, double got_re, double got_im, double re,
                    double im) {
  double dr = got_re - re, di = got_im - im;
  e->sig += re * re + im * im;
  e->err += dr * dr + di * di;
  e->peak = fmax(e->peak, fmax(fabs(re), fabs(im)));
  e->worst = fmax(e->worst, fmax(fabs(dr), fabs(di)));
}

static void fft_row(const char *name, const char *impl, unsigned n,
                    const char *input, const FftErr *e) {
  printf("| %s | %s | %u | %s | %.1f | %.1f |\n", name, impl, n, input,
         10.0 * log10(e->sig / e->err), 20.0 * log10(e->peak / e->worst));
}

/* kind 0 white, 1 tone (off-bin), 2 two tones, 3 white at -40 dB */
static void fft_input(uint64_t *st, int kind, double full, unsigned len,
                      double *v) {
  double f1 = 3.0 + (double)(test_rng_u32(st) % 50U) + 0.37;
  double f2 = f1 * 2.71 + 5.2;
  for (unsigned i = 0U; i < len; i++) {
    double r = (double)(int32_t)test_rng_u32(st) / 2147483648.0;
    double t = 6.283185307179586 * (double)(i / 2U) / (len / 2U);
    double a = (i & 1U) == 0U ? cos(f1 * t) : sin(f1 * t);
    double b = (i & 1U) == 0U ? cos(f2 * t) : -sin(f2 * t);
    double x = kind == 0
                   ? r
                   : (kind == 1 ? a : (kind == 2 ? 0.5 * (a + b) : r / 100.0));
    v[i] = fmin(fmax(floor(x * full + 0.5), -full), full - 1.0);
  }
}

/* mean error per bin over many blocks of white noise, in LSB of each output
 * format: the bias rounding leaves (2000 blocks; noise on a mean ~0.02) */
static void fd_fft_bias_rows(void) {
  enum { REPS = 2000 };
  static const unsigned sizes[2] = {256U, 1024U};
  static double re[1024], im[1024], m[4][2][1024];
  static fd_cq15 a15[1024];
  static fd_cq31 a31[1024];
  static q15_t c15[2048];
  static q31_t c31[2048];
  for (unsigned si = 0U; si < 2U; si++) {
    unsigned n = sizes[si];
    const arm_cfft_instance_q15 *i15 =
        n == 256U ? &arm_cfft_sR_q15_len256 : &arm_cfft_sR_q15_len1024;
    const arm_cfft_instance_q31 *i31 =
        n == 256U ? &arm_cfft_sR_q31_len256 : &arm_cfft_sR_q31_len1024;
    memset(m, 0, sizeof m);
    uint64_t st = 7U;
    for (int rep = 0; rep < REPS; rep++) {
      for (int q31 = 0; q31 <= 1; q31++) {
        for (unsigned i = 0U; i < n; i++) {
          uint32_t r0 = test_rng_u32(&st), r1 = test_rng_u32(&st);
          if (q31) {
            a31[i].re = c31[2U * i] = (q31_t)r0;
            a31[i].im = c31[2U * i + 1U] = (q31_t)r1;
          } else {
            a15[i].re = c15[2U * i] = (q15_t)(r0 >> 16);
            a15[i].im = c15[2U * i + 1U] = (q15_t)(r1 >> 16);
          }
          re[i] = q31 ? (double)(int32_t)r0 : (double)(int16_t)(r0 >> 16);
          im[i] = q31 ? (double)(int32_t)r1 : (double)(int16_t)(r1 >> 16);
        }
        ref_fft(re, im, n, 0);
        int32_t e = q31 ? fd_cfft_q31(a31, n) : fd_cfft_q15(a15, n);
        if (q31) {
          arm_cfft_q31(i31, c31, 0U, 1U);
        } else {
          arm_cfft_q15(i15, c15, 0U, 1U);
        }
        double u = ldexp(1.0, e);
        for (unsigned k = 0U; k < n; k++) {
          double fr = q31 ? a31[k].re : a15[k].re;
          double fi = q31 ? a31[k].im : a15[k].im;
          double cr = q31 ? c31[2U * k] : c15[2U * k];
          double ci = q31 ? c31[2U * k + 1U] : c15[2U * k + 1U];
          m[2 * q31][0][k] += fr - re[k] / u;
          m[2 * q31][1][k] += fi - im[k] / u;
          m[2 * q31 + 1][0][k] += cr - re[k] / n;
          m[2 * q31 + 1][1][k] += ci - im[k] / n;
        }
      }
    }
    for (int j = 0; j < 4; j++) {
      double other = 0.0;
      for (unsigned k = 1U; k < n; k++) {
        other = fmax(other, fmax(fabs(m[j][0][k]), fabs(m[j][1][k])) / REPS);
      }
      printf("| cfft %s | %s | %u | %+.2f | %.2f |\n", j < 2 ? "q15" : "q31",
             (j & 1) != 0 ? "CMSIS-DSP" : "flexdsp", n, (m[j][0][0] / REPS),
             other);
    }
  }
}

/* inputs on a 2^-23 grid, so the double reference starts from them exactly */
static void fd_fft_f32_rows(void) {
  static const char *const kinds[4] = {"white", "tone", "two tones",
                                       "white, -40 dB"};
  enum { REPS = 40 };
  static double v[2048], re[1024], im[1024];
  static float fx[2048], cx[2048], cy[1024];
  static fd_cq31 w[1024];
  static fm_q31 wr[512];
  arm_rfft_fast_instance_f32 ri;
  (void)arm_rfft_fast_init_512_f32(&ri);
  for (unsigned t = 0U; t < 3U; t++) {
    unsigned n = t == 0U ? 256U : (t == 1U ? 1024U : 512U);
    int real = t == 2U;
    for (int kind = 0; kind < 4; kind++) {
      FftErr e[2];
      memset(e, 0, sizeof e);
      uint64_t st = 299U + (uint64_t)kind;
      for (int rep = 0; rep < REPS; rep++) {
        unsigned len = real ? n : 2U * n;
        fft_input(&st, kind, 8388608.0, len, v);
        for (unsigned i = 0U; i < len; i++) {
          fx[i] = cx[i] = (float)(v[i] / 8388608.0);
        }
        for (unsigned i = 0U; i < n; i++) {
          re[i] = real ? (double)fx[i] : (double)fx[2U * i];
          im[i] = real ? 0.0 : (double)fx[2U * i + 1U];
        }
        ref_fft(re, im, n, 0);
        if (real) {
          fd_rfft_f32(fx, n, wr);
          arm_rfft_fast_f32(&ri, cx, cy, 0U);
          for (unsigned k = 0U; k <= n / 2U; k++) {
            unsigned j = k == n / 2U ? 1U : 2U * k;
            double fi = k == 0U || k == n / 2U ? 0.0 : (double)fx[2U * k + 1U];
            double ci = k == 0U || k == n / 2U ? 0.0 : (double)cy[2U * k + 1U];
            fft_add(&e[0], (double)fx[j], fi, re[k], im[k]);
            fft_add(&e[1], (double)cy[j], ci, re[k], im[k]);
          }
        } else {
          fd_cfft_f32((fd_cf32 *)(void *)fx, n, w);
          arm_cfft_f32(n == 256U ? &arm_cfft_sR_f32_len256
                                 : &arm_cfft_sR_f32_len1024,
                       cx, 0U, 1U);
          for (unsigned k = 0U; k < n; k++) {
            fft_add(&e[0], (double)fx[2U * k], (double)fx[2U * k + 1U], re[k],
                    im[k]);
            fft_add(&e[1], (double)cx[2U * k], (double)cx[2U * k + 1U], re[k],
                    im[k]);
          }
        }
      }
      fft_row(real ? "rfft f32" : "cfft f32", "flexdsp", n, kinds[kind], &e[0]);
      fft_row(real ? "rfft f32" : "cfft f32", "CMSIS-DSP", n, kinds[kind],
              &e[1]);
    }
  }
}

static void fd_fft_rows(void) {
  static const char *const kinds[4] = {"white", "tone", "two tones",
                                       "white, -40 dB"};
  static const unsigned sizes[3] = {64U, 256U, 1024U};
  enum { REPS = 40 };
  static double v[2048], re[1024], im[1024];
  static fd_cq15 a15[1024];
  static fd_cq31 a31[1024];
  static q15_t c15[2048];
  static q31_t c31[2048];
  for (unsigned si = 0U; si < 3U; si++) {
    unsigned n = sizes[si];
    const arm_cfft_instance_q15 *i15 =
        n == 64U
            ? &arm_cfft_sR_q15_len64
            : (n == 256U ? &arm_cfft_sR_q15_len256 : &arm_cfft_sR_q15_len1024);
    const arm_cfft_instance_q31 *i31 =
        n == 64U
            ? &arm_cfft_sR_q31_len64
            : (n == 256U ? &arm_cfft_sR_q31_len256 : &arm_cfft_sR_q31_len1024);
    for (int kind = 0; kind < 4; kind++) {
      FftErr e[4];
      memset(e, 0, sizeof e);
      uint64_t st = 99U + (uint64_t)kind;
      for (int rep = 0; rep < REPS; rep++) {
        for (int q31 = 0; q31 <= 1; q31++) {
          double full = q31 ? 2147483648.0 : 32768.0;
          fft_input(&st, kind, full, 2U * n, v);
          for (unsigned i = 0U; i < n; i++) {
            re[i] = v[2U * i];
            im[i] = v[2U * i + 1U];
          }
          ref_fft(re, im, n, 0);
          for (unsigned i = 0U; i < 2U * n; i++) {
            if (q31) {
              c31[i] = (q31_t)v[i];
            } else {
              c15[i] = (q15_t)v[i];
            }
          }
          for (unsigned i = 0U; i < n; i++) {
            if (q31) {
              a31[i].re = c31[2U * i];
              a31[i].im = c31[2U * i + 1U];
            } else {
              a15[i].re = c15[2U * i];
              a15[i].im = c15[2U * i + 1U];
            }
          }
          int32_t x = q31 ? fd_cfft_q31(a31, n) : fd_cfft_q15(a15, n);
          if (q31) {
            arm_cfft_q31(i31, c31, 0U, 1U);
          } else {
            arm_cfft_q15(i15, c15, 0U, 1U);
          }
          double u = ldexp(1.0, x);
          for (unsigned k = 0U; k < n; k++) {
            double fr = q31 ? a31[k].re : a15[k].re;
            double fi = q31 ? a31[k].im : a15[k].im;
            double cr = q31 ? c31[2U * k] : c15[2U * k];
            double ci = q31 ? c31[2U * k + 1U] : c15[2U * k + 1U];
            fft_add(&e[2 * q31], fr * u, fi * u, re[k], im[k]);
            fft_add(&e[2 * q31 + 1], cr * n, ci * n, re[k], im[k]);
          }
        }
      }
      fft_row("cfft q15", "flexdsp", n, kinds[kind], &e[0]);
      fft_row("cfft q15", "CMSIS-DSP", n, kinds[kind], &e[1]);
      fft_row("cfft q31", "flexdsp", n, kinds[kind], &e[2]);
      fft_row("cfft q31", "CMSIS-DSP", n, kinds[kind], &e[3]);
    }
  }
  /* real transforms, n = 512 */
  static q15_t rs15[512], rd15[1024];
  static q31_t rs31[512], rd31[1024];
  static fm_q15 r15[512] __attribute__((aligned(4)));
  static fm_q31 r31[512];
  arm_rfft_instance_q15 ri15;
  arm_rfft_instance_q31 ri31;
  (void)arm_rfft_init_512_q15(&ri15, 0U, 1U);
  (void)arm_rfft_init_512_q31(&ri31, 0U, 1U);
  for (int kind = 0; kind < 4; kind++) {
    FftErr e[4];
    memset(e, 0, sizeof e);
    uint64_t st = 199U + (uint64_t)kind;
    for (int rep = 0; rep < REPS; rep++) {
      for (int q31 = 0; q31 <= 1; q31++) {
        double full = q31 ? 2147483648.0 : 32768.0;
        fft_input(&st, kind, full, 512U, v);
        for (unsigned i = 0U; i < 512U; i++) {
          re[i] = v[i];
          im[i] = 0.0;
          if (q31) {
            r31[i] = rs31[i] = (q31_t)v[i];
          } else {
            r15[i] = rs15[i] = (q15_t)v[i];
          }
        }
        ref_fft(re, im, 512U, 0);
        int32_t x = q31 ? fd_rfft_q31(r31, 512U) : fd_rfft_q15(r15, 512U);
        if (q31) {
          arm_rfft_q31(&ri31, rs31, rd31);
        } else {
          arm_rfft_q15(&ri15, rs15, rd15);
        }
        double u = ldexp(1.0, x);
        for (unsigned k = 0U; k <= 256U; k++) {
          double fr, fi;
          if (k == 0U || k == 256U) {
            fr = (q31 ? r31[k == 0U ? 0U : 1U] : r15[k == 0U ? 0U : 1U]) * u;
            fi = 0.0;
          } else {
            fr = (q31 ? r31[2U * k] : r15[2U * k]) * u;
            fi = (q31 ? r31[2U * k + 1U] : r15[2U * k + 1U]) * u;
          }
          double cr = (q31 ? rd31[2U * k] : rd15[2U * k]) * 512.0;
          double ci = (q31 ? rd31[2U * k + 1U] : rd15[2U * k + 1U]) * 512.0;
          fft_add(&e[2 * q31], fr, fi, re[k], im[k]);
          fft_add(&e[2 * q31 + 1], cr, ci, re[k], im[k]);
        }
      }
    }
    fft_row("rfft q15", "flexdsp", 512U, kinds[kind], &e[0]);
    fft_row("rfft q15", "CMSIS-DSP", 512U, kinds[kind], &e[1]);
    fft_row("rfft q31", "flexdsp", 512U, kinds[kind], &e[2]);
    fft_row("rfft q31", "CMSIS-DSP", 512U, kinds[kind], &e[3]);
  }
}

int main(void) {
#if FX_FPU_PATH
  printf("# flexlib accuracy with an FPU\n\n"
         "Generated by `make accuracy-fpu` on the host, with the FPU paths of "
         "the float\nfunctions (`FX_EMULATE_FPU`). The cases, references and "
         "units are those of\n[accuracy.md](accuracy.md).\n\n");
#else
  printf(
      "# flexlib accuracy\n\n"
      "Generated by `make accuracy` on the host: each flexmath and flexdsp "
      "function\nand the CMSIS-DSP function it replaces (built from the same "
      "sources as the\nbench), both against a `double` or exact reference. "
      "Errors are in LSBs of each\nfunction's own output format, or ULPs for "
      "float outputs; bias is the mean signed\nerror. CMSIS-DSP is built "
      "with its default flags (no ARM_MATH_ROUNDING), as on\nthe bench.\n\n");
#endif
  printf(
      "## flexmath\n\n"
      "| function | impl | inputs | max | mean | bias |\n"
      "|---|---|---|--:|--:|--:|\n");
  mul_q15();
  mul_q31();
  f32_to_q15();
  q31_to_f32();
  sqrt_q15();
  sqrt_q31();
  div_q15();
  div_q31();
  sin_q15();
  sin_q31();
  atan2_q15();
  atan2_q31();
  ln_rows();
  sincos_f32();
  atan2_f32();
  mat4_rows();
  quat_rows();
  printf("\n## flexdsp\n\n"
         "| function | impl | inputs | max | mean | bias |\n"
         "|---|---|---|--:|--:|--:|\n");
  fd_scale_rows();
  fd_q31_to_q15_rows();
  fd_dot_rows();
  fd_moment_rows();
  fd_complex_rows();
  fd_sums_f32_rows();
  fd_fir_rows();
  fd_fir_f32_rows();
  fd_biquad_f32_rows();
  fd_biquad_rows(0.01f, "Butterworth 4, fc 0.01", 1);
  fd_biquad_rows(0.0005f, "Butterworth 4, fc 5e-4", 0); /* Q2.14 b round to 0 */
  fd_conv_rows();
  fd_conv_f32_rows();
  fd_levinson_rows();
  fd_resample_rows();
  fd_lms_rows();
  fd_corr_fft_rows();
  printf("\n## flexdsp transforms\n\n"
         "Signal-to-noise against the exact DFT, and the largest bin over the "
         "largest\nerror, both in dB (the output formats differ: a block "
         "exponent here, X / n\nin CMSIS-DSP). %d blocks per row.\n\n"
         "| transform | impl | n | input | SNR dB | peak / max error dB |\n"
         "|---|---|--:|---|--:|--:|\n",
         40);
  fd_fft_rows();
  fd_fft_f32_rows();
  printf("\nMean error per bin over %d blocks of full-scale white noise, in "
         "LSB of "
         "each\noutput format: the bias of the rounding (flexdsp: ties down in "
         "the stages\nwithout twiddles; CMSIS-DSP: truncation).\n\n"
         "| transform | impl | n | DC, real part | other bins, largest |\n"
         "|---|---|--:|--:|--:|\n",
         2000);
  fd_fft_bias_rows();
  return 0;
}
