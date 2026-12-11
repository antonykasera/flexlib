/**
 * @file wrap_lms.cpp
 * @brief The LMS C++ class against its C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/lms.hpp"
#include "wrap.h"

using flexlib::dsp::Lms;

static_assert(pinned<Lms<fm_q31, 16>>());

static void lms_q15() {
  fm_q15 x[200], d[200], yc[200], ec[200], yw[200], ew[200];
  fill(x, 2);
  fill(d, 2);
  constexpr uint32_t LEN = FD_LMS_STATE_LEN(16U, 32U);
  FD_LmsQ15 f;
  int32_t wts[16];
  fm_q15 st[LEN];
  fd_lms_init_q15(&f, wts, 16U, st, LEN, 3277, FD_LMS_NORM);
  fd_lms_q15(&f, x, d, yc, ec, 200U);

  Lms<fm_q15, 16> w(3277, FD_LMS_NORM);
  w.process(x, d, yw, ew);
  CHECK(same(yc, yw) && same(ec, ew));

  fm_q15 hc[16], hw[16];
  fd_lms_coefs_q15(&f, hc);
  w.coefs(hw);
  CHECK(same(hc, hw));

  fd_lms_set_mu_q15(&f, 1000);
  w.set_mu(1000);
  fd_lms_reset_q15(&f);
  fd_lms_reset_q15(&w.c());
  fd_lms_q15(&f, x, d, yc, nullptr, 200U);
  w.process(x, d, yw, nullptr, 200U);
  CHECK(same(yc, yw));
}

static void lms_q31() {
  fm_q31 x[100], d[100], ec[100], ew[100];
  fill(x, 2);
  fill(d, 2);
  constexpr uint32_t LEN = FD_LMS_STATE_LEN(8U, 32U);
  FD_LmsQ31 f;
  int32_t wts[8];
  fm_q31 st[LEN];
  fd_lms_init_q31(&f, wts, 8U, st, LEN, 1 << 24, FD_LMS_SIGN);
  fd_lms_q31(&f, x, d, nullptr, ec, 100U);

  static Lms<fm_q31, 8> w;
  w.init(1 << 24, FD_LMS_SIGN);
#if __cplusplus >= 202002L
  w.process(std::span<const fm_q31>(x), std::span<const fm_q31>(d),
            std::span<fm_q31>(), std::span<fm_q31>(ew));
#else
  w.process(x, d, nullptr, ew, 100U);
#endif
  CHECK(same(ec, ew));
}

int main() {
  lms_q15();
  lms_q31();
  return report("wrap_lms");
}
