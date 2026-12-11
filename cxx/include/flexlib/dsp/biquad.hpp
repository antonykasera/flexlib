/**
 * @file biquad.hpp
 * @brief Biquad cascade that owns its coefficients and history, over
 * fd_biquad.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DSP_BIQUAD_HPP
#define FLEXLIB_DSP_BIQUAD_HPP

#include "fd_biquad.h"
#include "flexlib/detail/block.hpp"
#include <type_traits>

namespace flexlib::detail {

template <typename T, uint32_t Sections> struct BiquadStore {
  T c[5U * Sections];
  T state[FD_BIQUAD_STATE_LEN(Sections)];
};

template <uint32_t Sections> struct BiquadStore<float, Sections> {
  int32_t cu[10U * Sections];
  int32_t state[FD_BIQUAD_F32_STATE_LEN(Sections)];
};

template <typename T> struct BiquadOps;

template <> struct BiquadOps<fm_q15> {
  using type = FD_BiquadQ15;
  static FD_Status quantize(const FD_BiquadDesign *s, uint32_t n, fm_q15 *c,
                            uint32_t *bshift) noexcept {
    return fd_biquad_quantize_q15(s, n, c, bshift);
  }
  template <class S>
  static void init(type *f, uint32_t n, uint32_t bshift, S &s) noexcept {
    fd_biquad_init_q15(f, s.c, n, bshift, s.state);
  }
  static void reset(type *f) noexcept { fd_biquad_reset_q15(f); }
  static void run(type *f, const fm_q15 *x, fm_q15 *y, uint32_t n) noexcept {
    fd_biquad_q15(f, x, y, n);
  }
};

template <> struct BiquadOps<fm_q31> {
  using type = FD_BiquadQ31;
  static FD_Status quantize(const FD_BiquadDesign *s, uint32_t n, fm_q31 *c,
                            uint32_t *bshift) noexcept {
    return fd_biquad_quantize_q31(s, n, c, bshift);
  }
  template <class S>
  static void init(type *f, uint32_t n, uint32_t bshift, S &s) noexcept {
    fd_biquad_init_q31(f, s.c, n, bshift, s.state);
  }
  static void reset(type *f) noexcept { fd_biquad_reset_q31(f); }
  static void run(type *f, const fm_q31 *x, fm_q31 *y, uint32_t n) noexcept {
    fd_biquad_q31(f, x, y, n);
  }
};

template <> struct BiquadOps<float> {
  using type = FD_BiquadF32;
  template <class S>
  static void init(type *f, const float *c, uint32_t n, S &s) noexcept {
    fd_biquad_init_f32(f, c, s.cu, n, s.state);
  }
  static void reset(type *f) noexcept { fd_biquad_reset_f32(f); }
  static void run(type *f, const float *x, float *y, uint32_t n) noexcept {
    fd_biquad_f32(f, x, y, n);
  }
};

} // namespace flexlib::detail

namespace flexlib::dsp {

/** Cascade of Sections biquads over `fd_biquad_*`; T is fm_q15, fm_q31 or
 * float. It keeps a copy of the coefficients, in the layout of fd_biquad.h. */
template <typename T, uint32_t Sections>
class Biquad : public detail::Block<Biquad<T, Sections>, T> {
  static_assert(std::is_same_v<T, fm_q15> || std::is_same_v<T, fm_q31> ||
                    std::is_same_v<T, float>,
                "Biquad takes fm_q15, fm_q31 or float samples");
  static_assert(Sections >= 1U, "Biquad needs at least one section");
  static constexpr bool fixed = !std::is_same_v<T, float>;

public:
  /** The C state, `FD_BiquadQ15`, `FD_BiquadQ31` or `FD_BiquadF32`. */
  using C = typename detail::BiquadOps<T>::type;
  /** Coefficients, b0 b1 b2 a1 a2 per section. */
  static constexpr uint32_t coeffs = 5U * Sections;

  /** A cascade with no coefficients yet; butter(), design() or set() load
   * them. */
  constexpr Biquad() noexcept = default;
  /** A q15 or q31 cascade with coefficients c, the b divided by $2^bshift$. */
  template <bool F = fixed, std::enable_if_t<F, int> = 0>
  Biquad(const T (&c)[coeffs], uint32_t bshift) noexcept {
    set(c, bshift);
  }
  /** A float cascade with coefficients c. */
  template <bool F = fixed, std::enable_if_t<!F, int> = 0>
  explicit Biquad(const float (&c)[coeffs]) noexcept {
    set(c);
  }

  Biquad(const Biquad &) = delete;
  Biquad &operator=(const Biquad &) = delete;

  /** Load q15 or q31 coefficients, the b divided by $2^bshift$, and clear
   * the history. */
  template <bool F = fixed, std::enable_if_t<F, int> = 0>
  void set(const T (&c)[coeffs], uint32_t bshift) noexcept {
    for (uint32_t i = 0; i < coeffs; i++) {
      s_.c[i] = c[i];
    }
    detail::BiquadOps<T>::init(&f_, Sections, bshift, s_);
  }
  /** Load float coefficients and clear the history. */
  template <bool F = fixed, std::enable_if_t<!F, int> = 0>
  void set(const float (&c)[coeffs]) noexcept {
    detail::BiquadOps<T>::init(&f_, c, Sections, s_);
  }

  /** Load designed sections and clear the history. An error from
   * `fd_biquad_quantize_*` returns here and leaves the cascade as it was. */
  [[nodiscard]] FD_Status
  design(const FD_BiquadDesign (&s)[Sections]) noexcept {
    if constexpr (fixed) {
      T c[coeffs];
      uint32_t bshift = 0;
      const FD_Status st =
          detail::BiquadOps<T>::quantize(s, Sections, c, &bshift);
      if (st == FD_OK) {
        set(c, bshift);
      }
      return st;
    } else {
      float c[coeffs];
      for (uint32_t k = 0; k < Sections; k++) {
        c[5U * k + 0U] = s[k].b0;
        c[5U * k + 1U] = s[k].b1;
        c[5U * k + 2U] = s[k].b2;
        c[5U * k + 3U] = 2.0f - s[k].d1;
        c[5U * k + 4U] = s[k].d2 - 1.0f;
      }
      set(c);
      return FD_OK;
    }
  }

  /** Load a Butterworth lowpass or highpass of order $2 Sections$, corner f0
   * in cycles per sample, through fd_biquad_butter(). */
  [[nodiscard]] FD_Status butter(FD_Band band, float f0) noexcept {
    FD_BiquadDesign s[Sections];
    const FD_Status st = fd_biquad_butter(s, 2U * Sections, band, f0);
    return st == FD_OK ? design(s) : st;
  }

  using detail::Block<Biquad, T>::process;
  /** Filter n samples. */
  void process(const T *x, T *y, uint32_t n) noexcept {
    detail::BiquadOps<T>::run(&f_, x, y, n);
  }
  /** Filter one sample. */
  T step(const T &x) noexcept {
    T y;
    process(&x, &y, 1U);
    return y;
  }
  /** Clear the history. */
  void reset() noexcept { detail::BiquadOps<T>::reset(&f_); }

  /** The C state, for the `fd_biquad_*` functions. */
  C &c() noexcept { return f_; }
  /** The C state, for the `fd_biquad_*` functions. */
  const C &c() const noexcept { return f_; }

private:
  C f_{};
  detail::BiquadStore<T, Sections> s_{};
};

} // namespace flexlib::dsp

#endif // FLEXLIB_DSP_BIQUAD_HPP
