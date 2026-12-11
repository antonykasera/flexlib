/**
 * @file wrap.h
 * @brief Checks and random inputs shared by the wrap_*.cpp tests
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef WRAP_H
#define WRAP_H

#include "fu_rand.h"
#include <cstdio>
#include <cstring>
#include <type_traits>

static int failures;

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("%s:%d: %s\n", __FILE__, __LINE__, #cond);                   \
      failures++;                                                              \
    }                                                                          \
  } while (0)

template <class W> constexpr bool pinned() {
  return !std::is_copy_constructible_v<W> && !std::is_move_constructible_v<W> &&
         !std::is_copy_assignable_v<W> && !std::is_move_assignable_v<W>;
}

static FU_Xorshift32 rng = {0x2545F491U};

template <typename T> static T random_sample() {
  const uint32_t r = fu_xorshift32(&rng);
  if constexpr (std::is_same_v<T, float>) {
    return static_cast<float>(static_cast<int32_t>(r)) * 0x1p-31f;
  } else {
    return static_cast<T>(static_cast<int32_t>(r) >> (32 - 8 * sizeof(T)));
  }
}

/** Random values, divided by 2^shift for the integer types. */
template <typename T, size_t N> static void fill(T (&x)[N], int shift = 0) {
  for (T &v : x) {
    v = random_sample<T>();
    if constexpr (!std::is_same_v<T, float>) {
      v = static_cast<T>(v >> shift);
    }
  }
}

template <typename T, size_t N>
static bool same(const T (&a)[N], const T (&b)[N]) {
  return std::memcmp(a, b, sizeof a) == 0;
}

static int report(const char *name) {
  std::printf("%s (C++%ld): %s\n", name, __cplusplus / 100 % 100,
              failures ? "FAILED" : "ok");
  return failures != 0;
}

#endif /* WRAP_H */
