/**
 * @file use_cxx.cpp
 * @brief A C++ class of the CMSIS-Pack build
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/biquad.hpp"

extern "C" int32_t flexlib_pack_use_cxx(fm_q31 x);

int32_t flexlib_pack_use_cxx(fm_q31 x) {
  static flexlib::dsp::Biquad<fm_q31, 1> lp;
  if (lp.butter(FD_LOWPASS, 0.1f) != FD_OK) {
    return 0;
  }
  return lp.step(x);
}
