/**
 * @file wrap_mfcc.cpp
 * @brief The mel filter bank and DCT C++ classes against their C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/mfcc.hpp"
#include "wrap.h"

using namespace flexlib::dsp;

static_assert(pinned<Mel<256, 20>>() && pinned<Dct<20, 13>>());

static void mel() {
  uint16_t cnt[21], wt[129];
  FD_Mel m;
  CHECK(fd_mel_init(&m, cnt, wt, 256U, 16000U, 20U, 20U, 8000U) == FD_OK);
  static Mel<256, 20> w;
  CHECK(w.init(16000U, 20U, 8000U) == FD_OK);
  CHECK(w.init(16000U, 20U, 9000U) == FD_ERR_RANGE);
  CHECK(w.init(16000U, 20U, 8000U) == FD_OK);

  fm_q15 x[258];
  fill(x, 1);
  uint64_t yc[20], yw[20];
  const int32_t rc = fd_mel_q15(&m, x, 3, yc);
  CHECK(w.process(x, 3, yw) == rc && same(yc, yw));
}

static void dct() {
  fm_q31 c[20 * 13];
  FD_Dct d;
  CHECK(fd_dct2_init(&d, c, 20U, 13U) == FD_OK);
  static Dct<20, 13> w;
  CHECK(w.init() == FD_OK);

  fm_q31 x[20], yc[13], yw[13];
  fill(x, 2);
  fd_dct2_q31(&d, x, yc);
  w.process(x, yw);
  CHECK(same(yc, yw));

  std::array<fm_q31, 20> xa;
  std::array<fm_q31, 13> ya;
  std::memcpy(xa.data(), x, sizeof x);
  w.process(xa, ya);
  CHECK(std::memcmp(yc, ya.data(), sizeof yc) == 0);
}

int main() {
  mel();
  dct();
  return report("wrap_mfcc");
}
