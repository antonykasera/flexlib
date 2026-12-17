/**
 * @file filt.hpp
 * @brief DC blocker, one-pole smoother and moving average, over fd_filt.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DSP_FILT_HPP
#define FLEXLIB_DSP_FILT_HPP

#include "fd_filt.h"
#include "flexlib/detail/block.hpp"

namespace flexlib::dsp {

/** DC blocker over `fd_dcblock_*`, q15 or q31. */
template <typename T> class DcBlock : public detail::Block<DcBlock<T>, T> {
  static_assert(detail::is_fixed<T>, "DcBlock takes fm_q15 or fm_q31");

public:
  /** The C state, `FD_DcBlockQ15` or `FD_DcBlockQ31`. */
  using C = std::conditional_t<detail::is_q15<T>, FD_DcBlockQ15, FD_DcBlockQ31>;

  /** A blocker with pole a and zero history. */
  explicit DcBlock(T a) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_dcblock_init_q15(&d_, a);
    } else {
      fd_dcblock_init_q31(&d_, a);
    }
  }

  using detail::Block<DcBlock, T>::process;
  /** Filter n samples; y may be x. */
  void process(const T *x, T *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_dcblock_q15(&d_, x, y, n);
    } else {
      fd_dcblock_q31(&d_, x, y, n);
    }
  }
  /** Filter one sample. */
  T step(T x) noexcept {
    process(&x, &x, 1U);
    return x;
  }
  /** Clear the history. */
  void reset() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_dcblock_reset_q15(&d_);
    } else {
      fd_dcblock_reset_q31(&d_);
    }
  }

  /** The C state, for the `fd_dcblock_*` functions. */
  C &c() noexcept { return d_; }
  /** The C state, for the `fd_dcblock_*` functions. */
  const C &c() const noexcept { return d_; }

private:
  C d_;
};

/** One-pole smoother over `fd_onepole_*`, q15 or q31. */
template <typename T> class OnePole : public detail::Block<OnePole<T>, T> {
  static_assert(detail::is_fixed<T>, "OnePole takes fm_q15 or fm_q31");

public:
  /** The C state, `FD_OnePoleQ15` or `FD_OnePoleQ31`. */
  using C = std::conditional_t<detail::is_q15<T>, FD_OnePoleQ15, FD_OnePoleQ31>;

  /** A smoother with coefficient $a >= 0$ and output y0. */
  explicit OnePole(T a, T y0 = 0) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_onepole_init_q15(&p_, a, y0);
    } else {
      fd_onepole_init_q31(&p_, a, y0);
    }
  }

  /** a for a -3 dB corner at fc cycles per sample, $0 < fc < 0.5$. */
  static T coef(float fc) noexcept {
    if constexpr (detail::is_q15<T>) {
      return fd_onepole_coef_q15(fc);
    } else {
      return fd_onepole_coef_q31(fc);
    }
  }

  using detail::Block<OnePole, T>::process;
  /** Filter n samples; y may be x. */
  void process(const T *x, T *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_onepole_q15(&p_, x, y, n);
    } else {
      fd_onepole_q31(&p_, x, y, n);
    }
  }
  /** Filter one sample. */
  T step(T x) noexcept {
    process(&x, &x, 1U);
    return x;
  }
  /** Restart from output y0. */
  void reset(T y0 = 0) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_onepole_reset_q15(&p_, y0);
    } else {
      fd_onepole_reset_q31(&p_, y0);
    }
  }

  /** The C state, for the `fd_onepole_*` functions. */
  C &c() noexcept { return p_; }
  /** The C state, for the `fd_onepole_*` functions. */
  const C &c() const noexcept { return p_; }

private:
  C p_;
};

/** Moving average of the last N inputs over `fd_movavg_*`, q15 or q31,
 * holding the window. */
template <typename T, uint32_t N>
class MovAvg : public detail::Block<MovAvg<T, N>, T> {
  static_assert(detail::is_fixed<T>, "MovAvg takes fm_q15 or fm_q31");
  static_assert(N >= 1U, "MovAvg needs a window of at least one sample");

public:
  /** The C state, `FD_MovAvgQ15` or `FD_MovAvgQ31`. */
  using C = std::conditional_t<detail::is_q15<T>, FD_MovAvgQ15, FD_MovAvgQ31>;

  /** An average over a window of zeros. */
  MovAvg() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_movavg_init_q15(&m_, buf_, N);
    } else {
      fd_movavg_init_q31(&m_, buf_, N);
    }
  }

  MovAvg(const MovAvg &) = delete;
  MovAvg &operator=(const MovAvg &) = delete;

  /** Clear the history. */
  void reset() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_movavg_reset_q15(&m_);
    } else {
      fd_movavg_reset_q31(&m_);
    }
  }

  using detail::Block<MovAvg, T>::process;
  /** Filter n samples; y may be x. */
  void process(const T *x, T *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_movavg_q15(&m_, x, y, n);
    } else {
      fd_movavg_q31(&m_, x, y, n);
    }
  }
  /** Filter one sample. */
  T step(T x) noexcept {
    process(&x, &x, 1U);
    return x;
  }

  /** The C state, for the `fd_movavg_*` functions. */
  C &c() noexcept { return m_; }
  /** The C state, for the `fd_movavg_*` functions. */
  const C &c() const noexcept { return m_; }

private:
  C m_;
  T buf_[N];
};

} // namespace flexlib::dsp

#endif // FLEXLIB_DSP_FILT_HPP
