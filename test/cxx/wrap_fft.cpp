/**
 * @file wrap_fft.cpp
 * @brief The float FFT C++ classes against their C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/fft.hpp"
#include "wrap.h"

using namespace flexlib::dsp;

static void cfft() {
  fd_cf32 xc[64];
  std::array<fd_cf32, 64> xw;
  for (fd_cf32 &v : xc) {
    v.re = random_sample<float>();
    v.im = random_sample<float>();
  }
  std::memcpy(xw.data(), xc, sizeof xc);
  fd_cq31 work[64];
  fd_cfft_f32(xc, 64U, work);
  CfftF32<64> w;
  w.forward(xw);
  CHECK(std::memcmp(xc, xw.data(), sizeof xc) == 0);
  fd_icfft_f32(xc, 64U, work);
  w.inverse(xw.data());
  CHECK(std::memcmp(xc, xw.data(), sizeof xc) == 0);
}

static void rfft() {
  float xc[256], xw[256];
  fill(xc);
  std::memcpy(xw, xc, sizeof xc);
  fm_q31 work[256];
  fd_rfft_f32(xc, 256U, work);
  RfftF32<256> w;
  w.forward(xw);
  CHECK(same(xc, xw));
  fd_irfft_f32(xc, 256U, work);
  w.inverse(xw);
  CHECK(same(xc, xw));
}

int main() {
  cfft();
  rfft();
  return report("wrap_fft");
}
