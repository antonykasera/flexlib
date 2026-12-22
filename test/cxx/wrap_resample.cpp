/**
 * @file wrap_resample.cpp
 * @brief The resampler, half-band and CIC C++ classes against their C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/resample.hpp"
#include "wrap.h"

using namespace flexlib::dsp;

static_assert(pinned<Resample<fm_q15, 8, 3, 2>>() &&
              pinned<HalfbandDecim<fm_q31, 2>>() &&
              pinned<HalfbandInterp<fm_q15, 2>>());
static_assert(std::is_copy_constructible_v<Cic<fm_q15, 3, 8>>);
static_assert(
    !std::is_constructible_v<HalfbandDecim<fm_q15, 2>, const fm_q15 (&&)[4]>,
    "a half-band filter must reject a temporary hb");

static void resample() {
  static fm_q15 h[48];
  fill(h, 4);
  fm_q15 x[100], yc[150], yw[150];
  fill(x, 1);

  constexpr uint32_t LEN = FD_RESAMPLE_STATE_LEN(48U, 3U, 32U);
  FD_ResampleQ15 r;
  fm_q15 st[LEN];
  fd_resample_init_q15(&r, h, 48U, 3U, 2U, st, LEN);
  const uint32_t nc = fd_resample_q15(&r, x, yc, 100U);

  Resample<fm_q15, 48, 3, 2> w(h);
  const uint32_t nw = w.process(x, yw);
  CHECK(nc == nw && nc == 150U && same(yc, yw));

  fd_resample_reset_q15(&r);
  w.reset();
  CHECK(fd_resample_q15(&r, x, yc, 41U) == w.process(x, yw, 41U));
  CHECK(std::memcmp(yc, yw, 61U * sizeof yc[0]) == 0);
}

static void halfband() {
  float hf[8];
  CHECK(fd_halfband_design(hf, 4U, FD_WIN_HAMMING) == FD_OK);
  static fm_q31 hb31[8];
  static fm_q15 hb15[8];
  CHECK(fd_fir_quantize_q31(hf, hb31, 8U) == FD_OK);
  CHECK(fd_fir_quantize_q15(hf, hb15, 8U) == FD_OK);

  fm_q31 x[100], yc[50], yw[50];
  fill(x, 1);
  FD_HalfbandDecimQ31 d;
  fm_q31 st[FD_HALFBAND_DECIM_STATE_LEN(4U, 32U)];
  fd_halfband_decim_init_q31(&d, hb31, 4U, st,
                             FD_HALFBAND_DECIM_STATE_LEN(4U, 32U));
  const uint32_t nc = fd_halfband_decim_q31(&d, x, yc, 100U);
  HalfbandDecim<fm_q31, 4> w(hb31);
  CHECK(w.process(x, yw) == nc && same(yc, yw));
  fd_halfband_decim_reset_q31(&d);
  w.reset();
  CHECK(fd_halfband_decim_q31(&d, x, yc, 9U) == w.process(x, yw, 9U));
  CHECK(std::memcmp(yc, yw, 4U * sizeof yc[0]) == 0);

  fm_q15 u[50], zc[100], zw[100];
  fill(u, 1);
  FD_HalfbandInterpQ15 p;
  fm_q15 sp[FD_HALFBAND_INTERP_STATE_LEN(4U, 32U)];
  fd_halfband_interp_init_q15(&p, hb15, 4U, sp,
                              FD_HALFBAND_INTERP_STATE_LEN(4U, 32U));
  fd_halfband_interp_q15(&p, u, zc, 50U);
  HalfbandInterp<fm_q15, 4> v(hb15);
  v.process(u, zw);
  CHECK(same(zc, zw));
}

static void cic() {
  fm_q15 x[128];
  fill(x, 4);
  fm_q31 yc[16], yw[16];

  FD_Cic c;
  CHECK(fd_cic_init(&c, 3U, 8U, 12U) == FD_OK);
  const uint32_t nc = fd_cic_decim_q15(&c, x, yc, 128U);

  Cic<fm_q15, 3, 8> w;
  CHECK(w.init(12U) == FD_OK);
  CHECK(w.process(x, yw) == nc && nc == 16U && same(yc, yw));
  CHECK(w.gain() == fd_cic_gain(&c));

  Cic<fm_q15, 3, 8> v = w;
  v.reset();
  fd_cic_reset(&c);
  CHECK(v.process(x, yw, 20U) == fd_cic_decim_q15(&c, x, yc, 20U));
  CHECK(std::memcmp(yc, yw, 2U * sizeof yc[0]) == 0);

  Cic<fm_q31, 6, 1024> big;
  CHECK(big.init(32U) == FD_ERR_RANGE);
}

int main() {
  resample();
  halfband();
  cic();
  return report("wrap_resample");
}
