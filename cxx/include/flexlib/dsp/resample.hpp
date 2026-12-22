/**
 * @file resample.hpp
 * @brief Rational resampler, half-band filters and CIC decimator, over
 * fd_resample.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DSP_RESAMPLE_HPP
#define FLEXLIB_DSP_RESAMPLE_HPP

#include "fd_resample.h"
#include "flexlib/detail/block.hpp"

namespace flexlib::dsp {

/** Resampler by L / M over `fd_resample_*`, q15 or q31, with Taps taps at L
 * times the input rate and a chunk of Chunk inputs. h must outlive it. */
template <typename T, uint32_t Taps, uint32_t L, uint32_t M,
          uint32_t Chunk = 32>
class Resample
    : public detail::Block<Resample<T, Taps, L, M, Chunk>, T, T, L, M> {
  static constexpr uint32_t Len = FD_RESAMPLE_STATE_LEN(Taps, L, Chunk);
  static_assert(detail::is_fixed<T>, "Resample takes fm_q15 or fm_q31");
  static_assert(Taps >= 1U && L >= 1U && M >= 1U && Chunk >= 1U,
                "Resample needs a tap, factors and a chunk of at least one");
  static_assert(uint64_t{L} * Len + M < (uint64_t{1} << 32),
                "Resample needs L times the state length plus M below 2^32");

public:
  /** The C state, `FD_ResampleQ15` or `FD_ResampleQ31`. */
  using C =
      std::conditional_t<detail::is_q15<T>, FD_ResampleQ15, FD_ResampleQ31>;

  /** A resampler with no coefficients yet; init() sets them. */
  constexpr Resample() noexcept = default;
  /** A resampler with coefficients h and zero history. */
  explicit Resample(detail::Kept<T, Taps> h) noexcept { init(h); }

  Resample(const Resample &) = delete;
  Resample &operator=(const Resample &) = delete;

  /** Set the coefficients and clear the history. */
  void init(detail::Kept<T, Taps> h) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_resample_init_q15(&r_, h.data(), Taps, L, M, state_, Len);
    } else {
      fd_resample_init_q31(&r_, h.data(), Taps, L, M, state_, Len);
    }
  }

  using detail::Block<Resample, T, T, L, M>::process;
  /** Resample n samples; returns the outputs written, at most
   * $ceil(n L / M)$. y must not overlap x. */
  uint32_t process(const T *x, T *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      return fd_resample_q15(&r_, x, y, n);
    } else {
      return fd_resample_q31(&r_, x, y, n);
    }
  }
  /** Clear the history. */
  void reset() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_resample_reset_q15(&r_);
    } else {
      fd_resample_reset_q31(&r_);
    }
  }

  /** The C state, for the `fd_resample_*` functions. */
  C &c() noexcept { return r_; }
  /** The C state, for the `fd_resample_*` functions. */
  const C &c() const noexcept { return r_; }

private:
  C r_{};
  T state_[Len]{};
};

/** Half-band decimator by 2 over `fd_halfband_decim_*`, q15 or q31, from the
 * 2K taps of fd_halfband_design(). hb must outlive it. */
template <typename T, uint32_t K, uint32_t Chunk = 32>
class HalfbandDecim
    : public detail::Block<HalfbandDecim<T, K, Chunk>, T, T, 1U, 2U> {
  static_assert(detail::is_fixed<T>, "HalfbandDecim takes fm_q15 or fm_q31");
  static_assert(K >= 1U && Chunk >= 1U,
                "HalfbandDecim needs K and a chunk of at least one");

public:
  /** The C state, `FD_HalfbandDecimQ15` or `FD_HalfbandDecimQ31`. */
  using C = std::conditional_t<detail::is_q15<T>, FD_HalfbandDecimQ15,
                               FD_HalfbandDecimQ31>;

  /** A decimator with no coefficients yet; init() sets them. */
  constexpr HalfbandDecim() noexcept = default;
  /** A decimator with taps hb and zero history. */
  explicit HalfbandDecim(detail::Kept<T, 2U * K> hb) noexcept { init(hb); }

  HalfbandDecim(const HalfbandDecim &) = delete;
  HalfbandDecim &operator=(const HalfbandDecim &) = delete;

  /** Set the taps and clear the history. */
  void init(detail::Kept<T, 2U * K> hb) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_halfband_decim_init_q15(&d_, hb.data(), K, state_, Len);
    } else {
      fd_halfband_decim_init_q31(&d_, hb.data(), K, state_, Len);
    }
  }

  using detail::Block<HalfbandDecim, T, T, 1U, 2U>::process;
  /** Decimate n samples; returns the outputs written, n / 2 for even n. */
  uint32_t process(const T *x, T *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      return fd_halfband_decim_q15(&d_, x, y, n);
    } else {
      return fd_halfband_decim_q31(&d_, x, y, n);
    }
  }
  /** Clear the history. */
  void reset() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_halfband_decim_reset_q15(&d_);
    } else {
      fd_halfband_decim_reset_q31(&d_);
    }
  }

  /** The C state, for the `fd_halfband_*` functions. */
  C &c() noexcept { return d_; }
  /** The C state, for the `fd_halfband_*` functions. */
  const C &c() const noexcept { return d_; }

private:
  static constexpr uint32_t Len = FD_HALFBAND_DECIM_STATE_LEN(K, Chunk);
  C d_{};
  T state_[Len]{};
};

/** Half-band interpolator by 2 over `fd_halfband_interp_*`, q15 or q31, from
 * the 2K taps of fd_halfband_design(). hb must outlive it. */
template <typename T, uint32_t K, uint32_t Chunk = 32>
class HalfbandInterp
    : public detail::Block<HalfbandInterp<T, K, Chunk>, T, T, 2U, 1U> {
  static_assert(detail::is_fixed<T>, "HalfbandInterp takes fm_q15 or fm_q31");
  static_assert(K >= 1U && Chunk >= 1U,
                "HalfbandInterp needs K and a chunk of at least one");

public:
  /** The C state, `FD_HalfbandInterpQ15` or `FD_HalfbandInterpQ31`. */
  using C = std::conditional_t<detail::is_q15<T>, FD_HalfbandInterpQ15,
                               FD_HalfbandInterpQ31>;

  /** An interpolator with no coefficients yet; init() sets them. */
  constexpr HalfbandInterp() noexcept = default;
  /** An interpolator with taps hb and zero history. */
  explicit HalfbandInterp(detail::Kept<T, 2U * K> hb) noexcept { init(hb); }

  HalfbandInterp(const HalfbandInterp &) = delete;
  HalfbandInterp &operator=(const HalfbandInterp &) = delete;

  /** Set the taps and clear the history. */
  void init(detail::Kept<T, 2U * K> hb) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_halfband_interp_init_q15(&p_, hb.data(), K, state_, Len);
    } else {
      fd_halfband_interp_init_q31(&p_, hb.data(), K, state_, Len);
    }
  }

  using detail::Block<HalfbandInterp, T, T, 2U, 1U>::process;
  /** Interpolate n samples into 2n; y must not overlap x. */
  void process(const T *x, T *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_halfband_interp_q15(&p_, x, y, n);
    } else {
      fd_halfband_interp_q31(&p_, x, y, n);
    }
  }
  /** Clear the history. */
  void reset() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_halfband_interp_reset_q15(&p_);
    } else {
      fd_halfband_interp_reset_q31(&p_);
    }
  }

  /** The C state, for the `fd_halfband_*` functions. */
  C &c() noexcept { return p_; }
  /** The C state, for the `fd_halfband_*` functions. */
  const C &c() const noexcept { return p_; }

private:
  static constexpr uint32_t Len = FD_HALFBAND_INTERP_STATE_LEN(K, Chunk);
  C p_{};
  T state_[Len]{};
};

/** CIC decimator by Ratio of order Order over `fd_cic_*`, from q15 or q31
 * input to q31 output. init() sets the input width. */
template <typename T, uint32_t Order, uint32_t Ratio>
class Cic : public detail::Block<Cic<T, Order, Ratio>, T, fm_q31, 1U, Ratio> {
  static_assert(detail::is_fixed<T>, "Cic takes fm_q15 or fm_q31 input");
  static_assert(Order >= 1U && Order <= FD_CIC_MAX_ORDER && Ratio >= 1U,
                "Cic needs an order from 1 to FD_CIC_MAX_ORDER and a ratio");

public:
  /** A decimator with no input width yet; init() sets it. */
  constexpr Cic() noexcept = default;

  /** Set the input width, $1 <= in_bits <= 32$, and clear the registers.
   * FD_ERR_RANGE when in_bits plus the growth exceeds 64. */
  [[nodiscard]] FD_Status init(uint32_t in_bits) noexcept {
    return fd_cic_init(&c_, Order, Ratio, in_bits);
  }

  using detail::Block<Cic, T, fm_q31, 1U, Ratio>::process;
  /** Decimate n samples; returns the outputs written, n / Ratio from a fresh
   * start. */
  uint32_t process(const T *x, fm_q31 *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      return fd_cic_decim_q15(&c_, x, y, n);
    } else {
      return fd_cic_decim_q31(&c_, x, y, n);
    }
  }
  /** Clear the registers. */
  void reset() noexcept { fd_cic_reset(&c_); }
  /** The gain left in the output, Q2.30, from fd_cic_gain(). */
  int32_t gain() const noexcept { return fd_cic_gain(&c_); }

  /** The C state, for the `fd_cic_*` functions. */
  FD_Cic &c() noexcept { return c_; }
  /** The C state, for the `fd_cic_*` functions. */
  const FD_Cic &c() const noexcept { return c_; }

private:
  FD_Cic c_{};
};

} // namespace flexlib::dsp

#endif // FLEXLIB_DSP_RESAMPLE_HPP
