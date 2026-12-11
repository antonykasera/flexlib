/**
 * @file wrap_biquad.cpp
 * @brief The biquad C++ class against its C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/biquad.hpp"
#include "wrap.h"

using flexlib::dsp::Biquad;

static_assert(pinned<Biquad<fm_q31, 2>>() && pinned<Biquad<float, 1>>());

template <typename T> static FD_Status c_butter(T *c, uint32_t *bshift) {
  FD_BiquadDesign d[2];
  FD_Status st = fd_biquad_butter(d, 4U, FD_LOWPASS, 0.05f);
  if (st != FD_OK) {
    return st;
  }
  if constexpr (std::is_same_v<T, fm_q15>) {
    return fd_biquad_quantize_q15(d, 2U, c, bshift);
  } else {
    return fd_biquad_quantize_q31(d, 2U, c, bshift);
  }
}

static void biquad_q31() {
  fm_q31 c[10], st[FD_BIQUAD_STATE_LEN(2)], x[100], yc[100], yw[100];
  uint32_t bshift;
  fill(x);
  for (fm_q31 &v : x) {
    v /= 2;
  }
  CHECK(c_butter(c, &bshift) == FD_OK);
  FD_BiquadQ31 f;
  fd_biquad_init_q31(&f, c, 2U, bshift, st);
  fd_biquad_q31(&f, x, yc, 100);

  Biquad<fm_q31, 2> w;
  CHECK(w.butter(FD_LOWPASS, 0.05f) == FD_OK);
  w.process(x, yw);
  CHECK(same(yc, yw));

  Biquad<fm_q31, 2> v(c, bshift);
  v.process(x, yw);
  CHECK(same(yc, yw));

  fm_q31 y1;
  fd_biquad_reset_q31(&f);
  fd_biquad_q31(&f, x, &y1, 1U);
  fd_biquad_reset_q31(&v.c());
  CHECK(v.step(x[0]) == y1);

  CHECK(w.butter(FD_LOWPASS, 0.7f) == FD_ERR_RANGE);
  CHECK(w.butter(FD_BANDPASS, 0.05f) == FD_ERR_RANGE);
  w.reset();
  w.process(x, yw);
  CHECK(same(yc, yw));
}

static void biquad_q15() {
  fm_q15 c[10], st[FD_BIQUAD_STATE_LEN(2)], x[100], yc[100], yw[100];
  uint32_t bshift;
  fill(x);
  for (fm_q15 &v : x) {
    v = static_cast<fm_q15>(v / 2);
  }
  CHECK(c_butter(c, &bshift) == FD_OK);
  FD_BiquadQ15 f;
  fd_biquad_init_q15(&f, c, 2U, bshift, st);
  fd_biquad_q15(&f, x, yc, 100);

  Biquad<fm_q15, 2> w;
  CHECK(w.butter(FD_LOWPASS, 0.05f) == FD_OK);
  w.process(x, yw);
  CHECK(same(yc, yw));
}

static void biquad_f32() {
  FD_BiquadDesign d[1];
  CHECK(fd_biquad_design(d, FD_BQ_PEAK, 0.1f, 2.0f, 6.0f) == FD_OK);
  const float c[5] = {d[0].b0, d[0].b1, d[0].b2, 2.0f - d[0].d1,
                      d[0].d2 - 1.0f};
  float x[100], yc[100], yw[100];
  fill(x);
  int32_t cu[10], st[FD_BIQUAD_F32_STATE_LEN(1)];
  FD_BiquadF32 f;
  fd_biquad_init_f32(&f, c, cu, 1U, st);
  fd_biquad_f32(&f, x, yc, 100);

  Biquad<float, 1> w;
  CHECK(w.design(d) == FD_OK);
  w.process(x, yw);
  CHECK(same(yc, yw));

  Biquad<float, 1> v(c);
  v.process(x, yw);
  CHECK(same(yc, yw));
}

int main() {
  biquad_q31();
  biquad_q15();
  biquad_f32();
  return report("wrap_biquad");
}
