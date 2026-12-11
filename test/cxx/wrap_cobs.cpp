/**
 * @file wrap_cobs.cpp
 * @brief The COBS receiver C++ class against its C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/utils/cobs.hpp"
#include "wrap.h"

using flexlib::utils::CobsRx;

static_assert(pinned<CobsRx<32>>());

static void receive() {
  uint8_t wire[256];
  size_t n = 0;
  for (size_t len : {5U, 0U, 40U, 20U, 1U}) {
    uint8_t frame[40];
    for (size_t k = 0; k < len; k++) {
      frame[k] = static_cast<uint8_t>(fu_xorshift32(&rng) % 3U);
    }
    n += fu_cobs_encode(wire + n, frame, len);
    wire[n++] = 0;
  }
  wire[n++] = 0x05;
  wire[n++] = 0x00;

  uint8_t cbuf[32];
  FU_CobsRx c;
  fu_cobs_rx_init(&c, cbuf, sizeof cbuf);
  CobsRx<32> w;
  int frames = 0;
  for (size_t i = 0; i < n; i++) {
    size_t lc = 0, lw = 0;
    const bool gc = fu_cobs_rx_byte(&c, wire[i], &lc);
    const bool gw = w.feed(wire[i], lw);
    CHECK(gc == gw);
    if (gc) {
      CHECK(lc == lw && std::memcmp(cbuf, w.frame(), lc) == 0);
      frames++;
    }
  }
  CHECK(frames == 4 && c.errors == w.errors() && w.errors() == 2U);
}

int main() {
  receive();
  return report("wrap_cobs");
}
