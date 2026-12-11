/**
 * @file wrap_ring.cpp
 * @brief The ring buffer and queue C++ classes against their C calls
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flexlib/utils/ring.hpp"
#include "wrap.h"

using flexlib::utils::Queue;
using flexlib::utils::Ring;

static_assert(pinned<Ring<16>>() && pinned<Queue<uint32_t, 4>>());

static void ring_ops() {
  FU_Xorshift32 pick;
  fu_xorshift32_seed(&pick, 7U);
  uint8_t cbuf[16];
  FU_Ring c;
  fu_ring_init(&c, cbuf, sizeof cbuf);
  Ring<16> w;

  uint8_t next = 0;
  for (int i = 0; i < 2000; i++) {
    uint8_t src[24], a[24], b[24];
    const size_t n = fu_xorshift32_below(&pick, 24U);
    for (size_t k = 0; k < n; k++) {
      src[k] = next++;
    }
    switch (fu_xorshift32_below(&pick, 6U)) {
    case 0:
      CHECK(fu_ring_put(&c, src[0]) == w.put(src[0]));
      break;
    case 1: {
      uint8_t x = 0, y = 0;
      const bool gc = fu_ring_get(&c, &x);
      const bool gw = w.get(y);
      CHECK(gc == gw && x == y);
      break;
    }
    case 2:
      CHECK(fu_ring_write(&c, src, n) == w.write(src, n));
      break;
    case 3: {
      const size_t k = fu_ring_read(&c, a, n);
      CHECK(k == w.read(b, n) && std::memcmp(a, b, k) == 0);
      break;
    }
    case 4: {
      const size_t k = fu_ring_peek(&c, a, n);
      CHECK(k == w.peek(b, n) && std::memcmp(a, b, k) == 0);
      break;
    }
    default: {
      const size_t s = n < fu_ring_used(&c) ? n : fu_ring_used(&c);
      fu_ring_skip(&c, s);
      w.skip(s);
      break;
    }
    }
    CHECK(fu_ring_used(&c) == w.used() && fu_ring_free(&c) == w.free());
    size_t lc = 0, lw = 0;
    const uint8_t *pc = fu_ring_span(&c, &lc);
    const uint8_t *pw = w.span(lw);
    CHECK(lc == lw && std::memcmp(pc, pw, lc) == 0);
  }
}

static void ring_interop() {
  Ring<8> w;
  const uint8_t in[5] = {1, 2, 3, 4, 5};
  CHECK(fu_ring_write(&w.c(), in, sizeof in) == 5U);
  uint8_t out[5] = {};
  CHECK(w.read(out, sizeof out) == 5U);
  CHECK(std::memcmp(in, out, sizeof in) == 0);
}

static void ring_dma() {
  const uint8_t dma[8] = {10, 11, 12, 13, 14, 15, 16, 17};
  Ring<16> w;
  size_t pos = 0;
  CHECK(w.from_dma(dma, pos, 3U) == 5U && pos == 5U);
  uint8_t out[5] = {};
  CHECK(w.read(out, sizeof out) == 5U && out[0] == 10 && out[4] == 14);
}

struct Sample {
  int16_t x, y;
  uint32_t t;
};

static void queue() {
  Sample cbuf[4];
  FU_Queue c;
  fu_queue_init(&c, cbuf, 4U, sizeof(Sample));
  Queue<Sample, 4> w;
  for (uint32_t i = 0; i < 6U; i++) {
    const Sample s = {static_cast<int16_t>(i), static_cast<int16_t>(-i), i};
    CHECK(fu_queue_push(&c, &s) == w.push(s));
  }
  CHECK(w.used() == 4U && fu_queue_used(&c) == 4U);
  for (uint32_t i = 0; i < 5U; i++) {
    Sample a = {}, b = {};
    const bool pc = fu_queue_pop(&c, &a);
    const bool pw = w.pop(b);
    CHECK(pc == pw && std::memcmp(&a, &b, sizeof a) == 0);
  }
  const Sample s = {7, 8, 9};
  CHECK(fu_queue_push(&w.c(), &s));
  Sample r = {};
  CHECK(w.pop(r) && r.t == 9U);
}

int main() {
  ring_ops();
  ring_interop();
  ring_dma();
  queue();
  return report("wrap_ring");
}
