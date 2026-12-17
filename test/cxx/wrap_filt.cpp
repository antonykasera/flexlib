/**
 * @file wrap_filt.cpp
 * @brief The DC blocker, one-pole and moving-average C++ classes against their
 * C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/filt.hpp"
#include "wrap.h"

using namespace flexlib::dsp;

static_assert(pinned<MovAvg<fm_q15, 8>>());
static_assert(std::is_copy_constructible_v<DcBlock<fm_q15>> &&
              std::is_copy_constructible_v<OnePole<fm_q31>>);

static void dcblock() {
  fm_q15 x[100], yc[100], yw[100];
  fill(x, 1);
  FD_DcBlockQ15 d;
  fd_dcblock_init_q15(&d, 32440);
  fd_dcblock_q15(&d, x, yc, 100U);

  DcBlock<fm_q15> w(32440);
  w.process(x, yw, 60U);
  for (uint32_t i = 60U; i < 100U; i++) {
    yw[i] = w.step(x[i]);
  }
  CHECK(same(yc, yw));
  w.reset();
  w.process(x, yw);
  CHECK(same(yc, yw));
}

static void onepole() {
  const fm_q31 a = OnePole<fm_q31>::coef(0.01f);
  CHECK(a == fd_onepole_coef_q31(0.01f));
  fm_q31 x[100], yc[100], yw[100];
  fill(x, 1);
  FD_OnePoleQ31 p;
  fd_onepole_init_q31(&p, a, 1000);
  fd_onepole_q31(&p, x, yc, 100U);

  OnePole<fm_q31> w(a, 1000);
  std::memcpy(yw, x, sizeof x);
  w.process(yw, yw, 100U);
  CHECK(same(yc, yw));
  w.reset(1000);
  w.process(x, yw);
  CHECK(same(yc, yw));
}

template <typename T, uint32_t N> static void movavg() {
  T x[100], yc[100], yw[100];
  fill(x, 1);
  T buf[N];
  typename MovAvg<T, N>::C m;
  if constexpr (std::is_same_v<T, fm_q15>) {
    fd_movavg_init_q15(&m, buf, N);
    fd_movavg_q15(&m, x, yc, 100U);
  } else {
    fd_movavg_init_q31(&m, buf, N);
    fd_movavg_q31(&m, x, yc, 100U);
  }
  MovAvg<T, N> w;
  w.process(x, yw);
  CHECK(same(yc, yw));
  w.reset();
  w.process(x, yw);
  CHECK(same(yc, yw));
}

int main() {
  dcblock();
  onepole();
  movavg<fm_q15, 8>();
  movavg<fm_q31, 5>();
  return report("wrap_filt");
}
