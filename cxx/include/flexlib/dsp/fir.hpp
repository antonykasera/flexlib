/**
 * @file fir.hpp
 * @brief FIR filters, decimators and interpolators that own their history,
 * over fd_fir.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DSP_FIR_HPP
#define FLEXLIB_DSP_FIR_HPP

#include "fd_fir.h"
#include "flexlib/detail/block.hpp"

namespace flexlib::detail {

template <typename T, uint32_t Taps, uint32_t Len> struct FirStore {
  T state[Len];
};

template <uint32_t Taps, uint32_t Len> struct FirStore<float, Taps, Len> {
  fm_q31 hq[Taps];
  float xs[Len];
  fm_q31 state[Len];
};

template <typename T> struct FirOps;

template <> struct FirOps<fm_q15> {
  using type = FD_FirQ15;
  template <class S>
  static void init(type *f, const fm_q15 *h, uint32_t taps, S &s) noexcept {
    fd_fir_init_q15(f, h, taps, s.state, sizeof s.state / sizeof s.state[0]);
  }
  static void reset(type *f) noexcept { fd_fir_reset_q15(f); }
  static void run(type *f, const fm_q15 *x, fm_q15 *y, uint32_t n) noexcept {
    fd_fir_q15(f, x, y, n);
  }
  static fm_q15 sample(type *f, fm_q15 x) noexcept {
    return fd_fir_sample_q15(f, x);
  }
};

template <> struct FirOps<fm_q31> {
  using type = FD_FirQ31;
  template <class S>
  static void init(type *f, const fm_q31 *h, uint32_t taps, S &s) noexcept {
    fd_fir_init_q31(f, h, taps, s.state, sizeof s.state / sizeof s.state[0]);
  }
  static void reset(type *f) noexcept { fd_fir_reset_q31(f); }
  static void run(type *f, const fm_q31 *x, fm_q31 *y, uint32_t n) noexcept {
    fd_fir_q31(f, x, y, n);
  }
  static fm_q31 sample(type *f, fm_q31 x) noexcept {
    return fd_fir_sample_q31(f, x);
  }
};

template <> struct FirOps<float> {
  using type = FD_FirF32;
  template <class S>
  static void init(type *f, const float *h, uint32_t taps, S &s) noexcept {
    fd_fir_init_f32(f, h, s.hq, taps, s.xs, s.state,
                    sizeof s.state / sizeof s.state[0]);
  }
  static void reset(type *f) noexcept { fd_fir_reset_f32(f); }
  static void run(type *f, const float *x, float *y, uint32_t n) noexcept {
    fd_fir_f32(f, x, y, n);
  }
  static float sample(type *f, float x) noexcept {
    return fd_fir_sample_f32(f, x);
  }
};

} // namespace flexlib::detail

namespace flexlib::dsp {

/** FIR filter over `fd_fir_*`, fm_q15, fm_q31 or float, with the history for
 * Taps taps and a chunk of Chunk samples. q15 and q31 keep a pointer to h. */
template <typename T, uint32_t Taps, uint32_t Chunk = 32>
class Fir : public detail::Block<Fir<T, Taps, Chunk>, T> {
  static_assert(detail::is_fixed<T> || std::is_same_v<T, float>,
                "Fir takes fm_q15, fm_q31 or float samples");
  static_assert(Taps >= 1U && Chunk >= 1U,
                "Fir needs at least one tap and a chunk of one sample");
  using Coefs = std::conditional_t<detail::is_fixed<T>, detail::Kept<T, Taps>,
                                   detail::Copied<T, Taps>>;

public:
  /** The C state, `FD_FirQ15`, `FD_FirQ31` or `FD_FirF32`. */
  using C = typename detail::FirOps<T>::type;

  /** A filter with no coefficients yet; init() sets them. */
  constexpr Fir() noexcept = default;
  /** A filter with coefficients h and zero history. */
  explicit Fir(Coefs h) noexcept { init(h); }

  Fir(const Fir &) = delete;
  Fir &operator=(const Fir &) = delete;

  /** Set the coefficients and clear the history. */
  void init(Coefs h) noexcept {
    detail::FirOps<T>::init(&f_, h.data(), Taps, s_);
  }

  using detail::Block<Fir, T>::process;
  /** Filter n samples. */
  void process(const T *x, T *y, uint32_t n) noexcept {
    detail::FirOps<T>::run(&f_, x, y, n);
  }
  /** Filter one sample. */
  T step(T x) noexcept { return detail::FirOps<T>::sample(&f_, x); }
  /** Clear the history. */
  void reset() noexcept { detail::FirOps<T>::reset(&f_); }

  /** The C state, for the `fd_fir_*` functions. */
  C &c() noexcept { return f_; }
  /** The C state, for the `fd_fir_*` functions. */
  const C &c() const noexcept { return f_; }

private:
  C f_{};
  detail::FirStore<T, Taps, FD_FIR_STATE_LEN(Taps, Chunk)> s_{};
};

/** Decimator by M over `fd_fir_decim_*`, q15 or q31, with the history for
 * Taps taps and a chunk of Chunk samples. h must outlive it. */
template <typename T, uint32_t Taps, uint32_t M, uint32_t Chunk = 32>
class FirDecim
    : public detail::Block<FirDecim<T, Taps, M, Chunk>, T, T, 1U, M> {
  static_assert(detail::is_fixed<T>, "FirDecim takes fm_q15 or fm_q31");
  static_assert(Taps >= 1U && M >= 1U && Chunk >= 1U,
                "FirDecim needs a tap, a factor and a chunk of at least one");

public:
  /** The C state, `FD_FirDecimQ15` or `FD_FirDecimQ31`. */
  using C =
      std::conditional_t<detail::is_q15<T>, FD_FirDecimQ15, FD_FirDecimQ31>;

  /** A decimator with no coefficients yet; init() sets them. */
  constexpr FirDecim() noexcept = default;
  /** A decimator with coefficients h and zero history. */
  explicit FirDecim(detail::Kept<T, Taps> h) noexcept { init(h); }

  FirDecim(const FirDecim &) = delete;
  FirDecim &operator=(const FirDecim &) = delete;

  /** Set the coefficients and clear the history. */
  void init(detail::Kept<T, Taps> h) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_fir_decim_init_q15(&d_, h.data(), Taps, M, state_, Len);
    } else {
      fd_fir_decim_init_q31(&d_, h.data(), Taps, M, state_, Len);
    }
  }

  using detail::Block<FirDecim, T, T, 1U, M>::process;
  /** Decimate n samples; returns the outputs written, n / M when n is a
   * multiple of M. */
  uint32_t process(const T *x, T *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      return fd_fir_decim_q15(&d_, x, y, n);
    } else {
      return fd_fir_decim_q31(&d_, x, y, n);
    }
  }
  /** Clear the history. */
  void reset() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_fir_decim_reset_q15(&d_);
    } else {
      fd_fir_decim_reset_q31(&d_);
    }
  }

  /** The C state, for the `fd_fir_decim_*` functions. */
  C &c() noexcept { return d_; }
  /** The C state, for the `fd_fir_decim_*` functions. */
  const C &c() const noexcept { return d_; }

private:
  static constexpr uint32_t Len = FD_FIR_STATE_LEN(Taps, Chunk);
  C d_{};
  T state_[Len]{};
};

/** Interpolator by L over `fd_fir_interp_*`, q15 or q31, with Taps taps at
 * L times the input rate and a chunk of Chunk inputs. h must outlive it. */
template <typename T, uint32_t Taps, uint32_t L, uint32_t Chunk = 32>
class FirInterp
    : public detail::Block<FirInterp<T, Taps, L, Chunk>, T, T, L, 1U> {
  static_assert(detail::is_fixed<T>, "FirInterp takes fm_q15 or fm_q31");
  static_assert(Taps >= 1U && L >= 1U && Chunk >= 1U,
                "FirInterp needs a tap, a factor and a chunk of at least one");

public:
  /** The C state, `FD_FirInterpQ15` or `FD_FirInterpQ31`. */
  using C =
      std::conditional_t<detail::is_q15<T>, FD_FirInterpQ15, FD_FirInterpQ31>;

  /** An interpolator with no coefficients yet; init() sets them. */
  constexpr FirInterp() noexcept = default;
  /** An interpolator with coefficients h and zero history. */
  explicit FirInterp(detail::Kept<T, Taps> h) noexcept { init(h); }

  FirInterp(const FirInterp &) = delete;
  FirInterp &operator=(const FirInterp &) = delete;

  /** Set the coefficients and clear the history. */
  void init(detail::Kept<T, Taps> h) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_fir_interp_init_q15(&p_, h.data(), Taps, L, state_, Len);
    } else {
      fd_fir_interp_init_q31(&p_, h.data(), Taps, L, state_, Len);
    }
  }

  using detail::Block<FirInterp, T, T, L, 1U>::process;
  /** Interpolate n samples into n L outputs; y must not overlap x. */
  void process(const T *x, T *y, uint32_t n) noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_fir_interp_q15(&p_, x, y, n);
    } else {
      fd_fir_interp_q31(&p_, x, y, n);
    }
  }
  /** Clear the history. */
  void reset() noexcept {
    if constexpr (detail::is_q15<T>) {
      fd_fir_interp_reset_q15(&p_);
    } else {
      fd_fir_interp_reset_q31(&p_);
    }
  }

  /** The C state, for the `fd_fir_interp_*` functions. */
  C &c() noexcept { return p_; }
  /** The C state, for the `fd_fir_interp_*` functions. */
  const C &c() const noexcept { return p_; }

private:
  static constexpr uint32_t Len = FD_FIR_INTERP_STATE_LEN(Taps, L, Chunk);
  C p_{};
  T state_[Len]{};
};

} // namespace flexlib::dsp

#endif // FLEXLIB_DSP_FIR_HPP
