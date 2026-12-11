/**
 * @file cobs.hpp
 * @brief COBS receiver that owns its frame buffer, over fu_cobs.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_UTILS_COBS_HPP
#define FLEXLIB_UTILS_COBS_HPP

#include "flexlib/detail/block.hpp"
#include "fu_cobs.h"

namespace flexlib::utils {

/** Byte-at-a-time COBS receiver over `fu_cobs_rx_*`, accepting frames of up
 * to Size decoded bytes. */
template <std::size_t Size> class CobsRx {
  static_assert(Size >= 1U, "CobsRx needs room for one byte");

public:
  /** A receiver waiting for a frame. */
  CobsRx() noexcept { fu_cobs_rx_init(&rx_, buf_, Size); }

  CobsRx(const CobsRx &) = delete;
  CobsRx &operator=(const CobsRx &) = delete;

  /** Feed one byte. True on the 0 that ends a good frame, which is then in
   * frame()[0, len) until the next call. */
  [[nodiscard]] bool feed(uint8_t b, std::size_t &len) noexcept {
    return fu_cobs_rx_byte(&rx_, b, &len);
  }
  /** The decoded frame. */
  const uint8_t *frame() const noexcept { return buf_; }
  /** Frames dropped as malformed or larger than Size. */
  uint32_t errors() const noexcept { return rx_.errors; }

  /** The C receiver, for the `fu_cobs_rx_*` functions. */
  FU_CobsRx &c() noexcept { return rx_; }
  /** The C receiver, for the `fu_cobs_rx_*` functions. */
  const FU_CobsRx &c() const noexcept { return rx_; }

private:
  FU_CobsRx rx_;
  uint8_t buf_[Size];
};

} // namespace flexlib::utils

#endif // FLEXLIB_UTILS_COBS_HPP
