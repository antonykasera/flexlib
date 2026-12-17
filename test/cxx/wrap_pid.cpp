/**
 * @file wrap_pid.cpp
 * @brief The PID C++ class against its C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/math/pid.hpp"
#include "wrap.h"

using flexlib::math::PidF32;
using flexlib::math::PidQ16;

static_assert(std::is_copy_constructible_v<PidQ16>);

static void pid_q16() {
  FM_PidQ16 c;
  fm_pid_init_q16(&c, 1 << 15, 1 << 10, 1 << 14, -(10 << 16), 10 << 16);
  PidQ16 w(1 << 15, 1 << 10, 1 << 14, -(10 << 16), 10 << 16);
  fm_q16 pv = 0;
  for (int i = 0; i < 500; i++) {
    const fm_q16 sp = i < 250 ? 5 << 16 : -(30 << 16);
    const fm_q16 uc = fm_pid_q16(&c, sp, pv);
    CHECK(w.step(sp, pv) == uc);
    pv += uc / 8;
  }
  fm_pid_reset_q16(&c, 3);
  w.reset(3);
  CHECK(fm_pid_q16(&c, 1 << 16, 0) == w.step(1 << 16, 0));
}

static void pid_f32() {
  FM_PidF32 c;
  fm_pid_init_f32(&c, 0.5f, 0.02f, 0.1f, -1.0f, 1.0f);
  PidF32 w;
  w.init(0.5f, 0.02f, 0.1f, -1.0f, 1.0f);
  float pv = 0.0f;
  for (int i = 0; i < 500; i++) {
    const float sp = i < 250 ? 0.7f : -3.0f;
    const float uc = fm_pid_f32(&c, sp, pv);
    const float uw = w.step(sp, pv);
    CHECK(std::memcmp(&uc, &uw, sizeof uc) == 0);
    pv += 0.1f * uc;
  }
  fm_pid_reset_f32(&w.c(), 0.25f);
  fm_pid_reset_f32(&c, 0.25f);
  const float a = fm_pid_f32(&c, 0.5f, 0.25f), b = w.step(0.5f, 0.25f);
  CHECK(std::memcmp(&a, &b, sizeof a) == 0);
}

int main() {
  pid_q16();
  pid_f32();
  return report("wrap_pid");
}
