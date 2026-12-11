/**
 * @file cxx_model.cpp
 * @brief The classes of fnn_tflite.py --cxx against the generated C
 *
 * check.py converts a streamed model as cxxr2 into app::models and builds this
 * file with it. Prints the outputs compared and how many differ.
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cxxr2.hpp"
#include <cstdio>
#include <cstring>
#include <type_traits>

using app::models::Cxxr2;
using app::models::Cxxr2Stream;

static_assert(!std::is_copy_constructible_v<Cxxr2Stream> &&
              !std::is_move_constructible_v<Cxxr2Stream>);
static_assert(Cxxr2::in_len == CXXR2_IN_LEN && Cxxr2::out_len == CXXR2_OUT_LEN);

static uint32_t seed = 1U;

static int8_t next() {
  seed = seed * 1664525U + 1013904223U;
  return static_cast<int8_t>(seed >> 24);
}

int main() {
  static Cxxr2 m;
  alignas(4) static uint8_t arena[CXXR2_ARENA_SIZE];
  unsigned compared = 0U, differ = 0U;
  for (int r = 0; r < 50; r++) {
    std::array<int8_t, Cxxr2::in_len> in;
    for (int8_t &v : in) {
      v = next();
    }
    std::array<int8_t, Cxxr2::out_len> got;
    int8_t want[CXXR2_OUT_LEN];
    m.run(in, got);
    cxxr2_run(in.data(), want, arena);
    compared += CXXR2_OUT_LEN;
    differ += std::memcmp(got.data(), want, sizeof want) != 0 ? CXXR2_OUT_LEN : 0U;
  }

  static Cxxr2Stream s;
  static CXXR2_Stream st;
  alignas(4) static uint8_t step_arena[CXXR2_STEP_ARENA_SIZE];
  cxxr2_stream_init(&st);
  unsigned windows = 0U;
  for (int t = 0; t < 400; t++) {
    int8_t col[CXXR2_STEP_IN_LEN], a[CXXR2_OUT_LEN], b[CXXR2_OUT_LEN];
    for (int8_t &v : col) {
      v = next();
    }
    const bool gw = s.step(col, a);
    const bool gc = cxxr2_step(&st, col, b, step_arena) != 0U;
    if (gw != gc) {
      differ += CXXR2_OUT_LEN;
    } else if (gc) {
      windows++;
      compared += CXXR2_OUT_LEN;
      differ += std::memcmp(a, b, sizeof a) != 0 ? CXXR2_OUT_LEN : 0U;
    }
  }
  std::printf("%u %u\n", compared, windows == 0U ? compared : differ);
  return 0;
}
