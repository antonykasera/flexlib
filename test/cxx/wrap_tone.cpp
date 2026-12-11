/**
 * @file wrap_tone.cpp
 * @brief The Goertzel, NCO and oscillator C++ classes against their C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/dsp/tone.hpp"
#include "wrap.h"

using namespace flexlib::dsp;

static_assert(std::is_copy_constructible_v<Goertzel> &&
              std::is_copy_constructible_v<Nco> &&
              std::is_copy_constructible_v<Osc>);

static void goertzel() {
  const uint32_t freq = 536870912U; // 1 kHz at 8 kHz
  fm_q15 x[205];
  fm_q31 x31[205];
  fill(x);
  fill(x31);

  FD_Goertzel g;
  fd_goertzel_init(&g, freq, 0U);
  fd_goertzel_q15(&g, x, 205U);
  Goertzel w(freq, 0U);
  w.feed(x);
  int64_t rc, ic, rw, iw;
  fd_goertzel_dft(&g, &rc, &ic);
  w.dft(rw, iw);
  CHECK(rc == rw && ic == iw && fd_goertzel_power(&g) == w.power());

  fd_goertzel_init(&g, freq, 16U);
  fd_goertzel_q31(&g, x31, 205U);
  Goertzel v(freq, 16U);
  v.feed(x31, 100U);
  v.feed(x31 + 100, 105U);
  CHECK(fd_goertzel_power(&g) == v.power());
  v.reset();
  fd_goertzel_reset(&g);
  CHECK(fd_goertzel_power(&g) == v.power());
}

static void nco() {
  FD_Nco o;
  fd_nco_init(&o, 7U, 0x01234567U, 3);
  fm_q15 sc[64], cc[64], sw[64], cw[64];
  fd_nco_q15(&o, sc, cc, 64U);
  fd_cq31 zc[32], zw[32];
  fd_nco_cplx_q31(&o, zc, 32U);

  Nco w(7U, 0x01234567U, 3);
  w.generate(sw, cw);
  w.cplx(zw);
  CHECK(same(sc, sw) && same(cc, cw) && same(zc, zw));
  CHECK(o.phase == w.c().phase && o.inc == w.c().inc);

  fm_q31 s31c[16], s31w[16];
  fd_nco_q31(&o, s31c, nullptr, 16U);
#if __cplusplus >= 202002L
  w.generate(std::span<fm_q31>(s31w), std::span<fm_q31>());
#else
  w.generate(s31w, static_cast<fm_q31 *>(nullptr), 16U);
#endif
  CHECK(same(s31c, s31w));
}

static void osc() {
  FD_Osc o;
  fd_osc_init(&o, 0x40000000U, 0x00A3D70AU);
  fm_q31 sc[300], cc[300], sw[300], cw[300];
  fd_osc_q31(&o, sc, cc, 300U);
  Osc w(0x40000000U, 0x00A3D70AU);
  std::array<fm_q31, 300> sa, ca;
  w.generate(sa, ca);
  std::memcpy(sw, sa.data(), sizeof sw);
  std::memcpy(cw, ca.data(), sizeof cw);
  CHECK(same(sc, sw) && same(cc, cw));
}

int main() {
  goertzel();
  nco();
  osc();
  return report("wrap_tone");
}
