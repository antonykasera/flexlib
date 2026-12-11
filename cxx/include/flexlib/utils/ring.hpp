/**
 * @file ring.hpp
 * @brief Byte ring and element queue that own their buffers, over fu_ring.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_UTILS_RING_HPP
#define FLEXLIB_UTILS_RING_HPP

#include "flexlib/detail/block.hpp"
#include "fu_ring.h"

namespace flexlib::utils {

/** Single-producer, single-consumer byte ring of Size bytes over
 * `fu_ring_*`, with the rules of fu_ring.h. */
template <std::size_t Size> class Ring {
  static_assert(Size >= 1U && Size <= (std::size_t{1} << 31) &&
                    (Size & (Size - 1U)) == 0U,
                "Ring needs a power of two up to 2^31 bytes");

public:
  /** An empty ring. */
  Ring() noexcept { fu_ring_init(&r_, buf_, Size); }

  Ring(const Ring &) = delete;
  Ring &operator=(const Ring &) = delete;

  /** Bytes waiting to be read. */
  std::size_t used() const noexcept { return fu_ring_used(&r_); }
  /** Bytes that can be written. */
  std::size_t free() const noexcept { return fu_ring_free(&r_); }

  /** Add one byte; false when full. */
  bool put(uint8_t b) noexcept { return fu_ring_put(&r_, b); }
  /** Take one byte into b; false when empty. */
  [[nodiscard]] bool get(uint8_t &b) noexcept { return fu_ring_get(&r_, &b); }

  /** Copy in as many of the n bytes as fit; returns the count. */
  std::size_t write(const void *src, std::size_t n) noexcept {
    return fu_ring_write(&r_, src, n);
  }
  /** Copy out up to n bytes; returns the count. */
  std::size_t read(void *dst, std::size_t n) noexcept {
    return fu_ring_read(&r_, dst, n);
  }
  /** read() that leaves the bytes in the ring. */
  std::size_t peek(void *dst, std::size_t n) const noexcept {
    return fu_ring_peek(&r_, dst, n);
  }
  /** Drop n bytes, at most used(). */
  void skip(std::size_t n) noexcept { fu_ring_skip(&r_, n); }

  /** The readable bytes up to the end of the buffer, len of them; release
   * them with skip() once sent. */
  const uint8_t *span(std::size_t &len) const noexcept {
    return fu_ring_span(&r_, &len);
  }

  /** Move the bytes a circular DMA wrote since the last call into the ring
   * through fu_ring_from_dma(); returns the count. */
  std::size_t from_dma(const void *dma_buf, std::size_t dma_size,
                       std::size_t &dma_pos, std::size_t remaining) noexcept {
    return fu_ring_from_dma(&r_, dma_buf, dma_size, &dma_pos, remaining);
  }
  /** from_dma() for a DMA buffer of N bytes. */
  template <std::size_t N>
  std::size_t from_dma(const uint8_t (&dma_buf)[N], std::size_t &dma_pos,
                       std::size_t remaining) noexcept {
    return fu_ring_from_dma(&r_, dma_buf, N, &dma_pos, remaining);
  }

  /** The C ring, for the `fu_ring_*` functions. */
  FU_Ring &c() noexcept { return r_; }
  /** The C ring, for the `fu_ring_*` functions. */
  const FU_Ring &c() const noexcept { return r_; }

private:
  FU_Ring r_;
  uint8_t buf_[Size];
};

/** Single-producer, single-consumer queue of Count elements of type T over
 * `fu_queue_*`, copied in and out by value. */
template <typename T, std::size_t Count> class Queue {
  static_assert(
      std::is_trivially_copyable_v<T>,
      "Queue copies elements with memcpy, which needs a trivially copyable T");
  static_assert(Count >= 1U && Count <= (std::size_t{1} << 31) &&
                    (Count & (Count - 1U)) == 0U,
                "Queue needs a power of two up to 2^31 elements");

public:
  /** An empty queue. */
  Queue() noexcept { fu_queue_init(&q_, buf_, Count, sizeof(T)); }

  Queue(const Queue &) = delete;
  Queue &operator=(const Queue &) = delete;

  /** Copy e in; false when full. */
  bool push(const T &e) noexcept { return fu_queue_push(&q_, &e); }
  /** Copy the oldest element into e; false when empty. */
  [[nodiscard]] bool pop(T &e) noexcept { return fu_queue_pop(&q_, &e); }
  /** Elements waiting. */
  std::size_t used() const noexcept { return fu_queue_used(&q_); }

  /** The C queue, for the `fu_queue_*` functions. */
  FU_Queue &c() noexcept { return q_; }
  /** The C queue, for the `fu_queue_*` functions. */
  const FU_Queue &c() const noexcept { return q_; }

private:
  FU_Queue q_;
  T buf_[Count];
};

} // namespace flexlib::utils

#endif // FLEXLIB_UTILS_RING_HPP
