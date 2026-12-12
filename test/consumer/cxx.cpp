/**
 * @file cxx.cpp
 * @brief The consumer program's C++ part, built with CONSUMER_CXX
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/flexlib.hpp"

extern "C" int32_t cxx_lowpass(void);

/* The output of a 4th-order Butterworth lowpass after 400 samples of a step
 * to 0.5 in q31: close to 2^30. */
int32_t cxx_lowpass(void) {
  static flexlib::dsp::Biquad<fm_q31, 2> lp;
  if (lp.butter(FD_LOWPASS, 0.05f) != FD_OK) {
    return 0;
  }
  fm_q31 y = 0;
  for (int i = 0; i < 400; i++) {
    y = lp.step(INT32_C(1) << 30);
  }
  return y;
}
