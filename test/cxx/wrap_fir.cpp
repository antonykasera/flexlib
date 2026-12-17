/**
 * @file wrap_fir.cpp
 * @brief The FIR C++ classes against their C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/fir.hpp"
#include "wrap.h"

using namespace flexlib::dsp;

static_assert(pinned<Fir<fm_q15, 4>>() && pinned<Fir<float, 4>>());
static_assert(pinned<FirDecim<fm_q15, 8, 2>>() &&
              pinned<FirInterp<fm_q31, 8, 2>>());
static_assert(!std::is_constructible_v<Fir<fm_q31, 3>, const fm_q31 (&&)[3]>,
              "a q31 filter must reject a temporary h");
static_assert(std::is_constructible_v<Fir<float, 3>, const float (&&)[3]>,
              "a float filter copies h");
static_assert(
    !std::is_constructible_v<FirDecim<fm_q31, 3, 2>, const fm_q31 (&&)[3]>,
    "a decimator must reject a temporary h");

constexpr uint32_t TAPS = 17, CHUNK = 8, LEN = FD_FIR_STATE_LEN(TAPS, CHUNK);

static void fir_q15() {
  static fm_q15 h[TAPS];
  fill(h, 3);
  fm_q15 x[100], yc[100], yw[100];
  fill(x);

  FD_FirQ15 f;
  fm_q15 st[LEN];
  fd_fir_init_q15(&f, h, TAPS, st, LEN);
  fd_fir_q15(&f, x, yc, 37);
  fd_fir_q15(&f, x + 37, yc + 37, 63);

  Fir<fm_q15, TAPS, CHUNK> w(h);
  w.process(x, yw, 37);
  w.process(x + 37, yw + 37, 63);
  CHECK(same(yc, yw));

  CHECK(fd_fir_sample_q15(&f, 1000) == w.step(1000));
  fd_fir_reset_q15(&w.c());
  fd_fir_reset_q15(&f);
  fd_fir_q15(&f, x, yc, 100);
  w.process(x, yw);
  CHECK(same(yc, yw));
}

static void fir_q31() {
  static fm_q31 h[TAPS];
  fill(h, 3);
  fm_q31 x[100], yc[100], yw[100];
  fill(x);

  FD_FirQ31 f;
  fm_q31 st[LEN];
  fd_fir_init_q31(&f, h, TAPS, st, LEN);
  fd_fir_q31(&f, x, yc, 100);

  static Fir<fm_q31, TAPS, CHUNK> w;
  w.init(h);
  w.process(x, yw);
  CHECK(same(yc, yw));

  w.reset();
  fd_fir_reset_q31(&f);
  std::array<fm_q31, 100> xa, ya;
  std::memcpy(xa.data(), x, sizeof x);
  w.process(xa, ya);
  fd_fir_q31(&f, x, yc, 100);
  CHECK(std::memcmp(yc, ya.data(), sizeof yc) == 0);

#if __cplusplus >= 202002L
  w.reset();
  w.process(std::span<const fm_q31>(x), std::span<fm_q31>(yw));
  fd_fir_reset_q31(&f);
  fd_fir_q31(&f, x, yc, 100);
  CHECK(same(yc, yw));
#endif
}

static void fir_f32() {
  float h[TAPS], x[100], yc[100], yw[100];
  fill(h);
  fill(x);

  FD_FirF32 f;
  fm_q31 hq[TAPS], st[LEN];
  float xs[LEN];
  fd_fir_init_f32(&f, h, hq, TAPS, xs, st, LEN);
  fd_fir_f32(&f, x, yc, 100);

  const std::array<float, TAPS> ha = [&] {
    std::array<float, TAPS> a;
    std::memcpy(a.data(), h, sizeof h);
    return a;
  }();
  Fir<float, TAPS, CHUNK> w(ha);
  w.process(x, yw);
  CHECK(same(yc, yw));
  CHECK(fd_fir_sample_f32(&f, 0.25f) == w.step(0.25f));
}

static void fir_decim() {
  static fm_q15 h[31];
  fill(h, 4);
  fm_q15 x[100], yc[25], yw[25];
  fill(x);

  FD_FirDecimQ15 d;
  fm_q15 st[FD_FIR_STATE_LEN(31U, 32U)];
  fd_fir_decim_init_q15(&d, h, 31U, 4U, st, FD_FIR_STATE_LEN(31U, 32U));
  const uint32_t nc = fd_fir_decim_q15(&d, x, yc, 37U);
  const uint32_t mc = fd_fir_decim_q15(&d, x + 37, yc + nc, 63U);

  FirDecim<fm_q15, 31, 4> w(h);
  const uint32_t nw = w.process(x, yw, 37U);
  const uint32_t mw = w.process(x + 37, yw + nw, 63U);
  CHECK(nc == nw && mc == mw && nc + mc == 25U && same(yc, yw));

  FirDecim<fm_q15, 31, 4> v(h);
  CHECK(v.process(x, yw) == 25U);
  fd_fir_decim_init_q15(&d, h, 31U, 4U, st, FD_FIR_STATE_LEN(31U, 32U));
  fd_fir_decim_q15(&d, x, yc, 100U);
  CHECK(same(yc, yw));
  w.reset();
  CHECK(w.process(x, yw) == 25U && same(yc, yw));
}

static void fir_interp() {
  static fm_q31 h[24];
  fill(h, 4);
  fm_q31 x[50], yc[150];
  fill(x, 1);

  FD_FirInterpQ31 p;
  fm_q31 st[FD_FIR_INTERP_STATE_LEN(24U, 3U, 32U)];
  fd_fir_interp_init_q31(&p, h, 24U, 3U, st,
                         FD_FIR_INTERP_STATE_LEN(24U, 3U, 32U));
  fd_fir_interp_q31(&p, x, yc, 50U);

  std::array<fm_q31, 50> xa;
  std::array<fm_q31, 150> ya;
  std::memcpy(xa.data(), x, sizeof x);
  FirInterp<fm_q31, 24, 3> w(h);
  w.process(xa, ya);
  CHECK(std::memcmp(yc, ya.data(), sizeof yc) == 0);
  w.reset();
  w.process(xa, ya);
  CHECK(std::memcmp(yc, ya.data(), sizeof yc) == 0);
}

int main() {
  fir_q15();
  fir_q31();
  fir_f32();
  fir_decim();
  fir_interp();
  return report("wrap_fir");
}
