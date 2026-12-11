/**
 * @file lms.hpp
 * @brief LMS adaptive filter that owns its weights and history, over fd_lms.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DSP_LMS_HPP
#define FLEXLIB_DSP_LMS_HPP

#include "fd_lms.h"
#include "flexlib/detail/block.hpp"

namespace flexlib::dsp {

/** LMS filter over `fd_lms_*`, q15 or q31, with Taps weights and the history
 * for a chunk of Chunk samples. */
template <typename T, uint32_t Taps, uint32_t Chunk = 32> class Lms {
  static_assert(detail::is_fixed<T>, "Lms takes fm_q15 or fm_q31");
  static_assert(Taps >= 1U && Chunk >= 1U,
                "Lms needs at least one tap and a chunk of one sample");

public:
  /** The C state, `FD_LmsQ15` or `FD_LmsQ31`. */
  using C = std::conditional_t<detail::is_q15<T>, FD_LmsQ15, FD_LmsQ31>;

  /** A filter that init() sets up. */
  constexpr Lms() noexcept = default;
  /** A filter with step size $mu >= 0$, update rule mode, and zero weights
   * and history. */
  Lms(T mu, FD_LmsMode mode) noexcept { init(mu, mode); }

  Lms(const Lms &) = delete;
  Lms &operator=(const Lms &) = delete;

  /** Set the step size and rule, and zero the weights and history. */
  void init(T mu, FD_LmsMode mode) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_lms_init_q15(&f_, w_, Taps, state_, Len, mu, mode);
    } else {
      fd_lms_init_q31(&f_, w_, Taps, state_, Len, mu, mode);
    }
  }

  /** Filter n samples of x and adapt towards d; y and e (may be null) get
   * the output and the error. */
  void process(const T *x, const T *d, T *y, T *e, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_lms_q15(&f_, x, d, y, e, n);
    } else {
      fd_lms_q31(&f_, x, d, y, e, n);
    }
  }
  /** process() over N samples. */
  template <std::size_t N>
  void process(const T (&x)[N], const T (&d)[N], T (&y)[N],
               T (&e)[N]) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    process(x, d, y, e, static_cast<uint32_t>(N));
  }
  /** process() over N samples. */
  template <std::size_t N>
  void process(const std::array<T, N> &x, const std::array<T, N> &d,
               std::array<T, N> &y, std::array<T, N> &e) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    process(x.data(), d.data(), y.data(), e.data(), static_cast<uint32_t>(N));
  }
#if __cplusplus >= 202002L
  /** process() over the samples of x. y or e may be empty. The other spans
   * match x in size. */
  void process(std::span<const T> x, std::span<const T> d, std::span<T> y,
               std::span<T> e) noexcept {
    FX_ASSERT(x.size() <= UINT32_MAX && d.size() == x.size() &&
              (y.empty() || y.size() == x.size()) &&
              (e.empty() || e.size() == x.size()));
    process(x.data(), d.data(), y.empty() ? nullptr : y.data(),
            e.empty() ? nullptr : e.data(), static_cast<uint32_t>(x.size()));
  }
#endif

  /** The taps in T's format, h[0] on the newest sample; applies the update
   * owed by the last sample. */
  void coefs(T (&h)[Taps]) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_lms_coefs_q15(&f_, h);
    } else {
      fd_lms_coefs_q31(&f_, h);
    }
  }
  /** Clear the history and keep the weights, with the last sample's update
   * applied. */
  void reset() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_lms_reset_q15(&f_);
    } else {
      fd_lms_reset_q31(&f_);
    }
  }
  /** Change the step size, $mu >= 0$, from the next sample's update on. */
  void set_mu(T mu) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_lms_set_mu_q15(&f_, mu);
    } else {
      fd_lms_set_mu_q31(&f_, mu);
    }
  }

  /** The C state, for the `fd_lms_*` functions. */
  C &c() noexcept { return f_; }
  /** The C state, for the `fd_lms_*` functions. */
  const C &c() const noexcept { return f_; }

private:
  static constexpr uint32_t Len = FD_LMS_STATE_LEN(Taps, Chunk);
  C f_{};
  int32_t w_[Taps]{};
  T state_[Len]{};
};

} // namespace flexlib::dsp

#endif // FLEXLIB_DSP_LMS_HPP
