/**
 * @file tone.hpp
 * @brief Goertzel detector, NCO and recursive oscillator, over fd_tone.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DSP_TONE_HPP
#define FLEXLIB_DSP_TONE_HPP

#include "fd_tone.h"
#include "flexlib/detail/block.hpp"

namespace flexlib::dsp {

/** Goertzel single-bin detector over `fd_goertzel_*`, for q15 or q31 input.
 * Frequencies are phase steps per sample, a full turn being $2^32$. */
class Goertzel {
public:
  /** A detector for phase step freq; $shift <= 31$, and $shift <= 16$ for
   * q15 input. */
  Goertzel(uint32_t freq, uint32_t shift) noexcept {
    fd_goertzel_init(&g_, freq, shift);
  }

  /** Feed n q15 samples. */
  void feed(const fm_q15 *x, uint32_t n) noexcept {
    fd_goertzel_q15(&g_, x, n);
  }
  /** Feed n q31 samples. */
  void feed(const fm_q31 *x, uint32_t n) noexcept {
    fd_goertzel_q31(&g_, x, n);
  }
  /** Feed the N samples of x. */
  template <typename T, std::size_t N> void feed(const T (&x)[N]) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    feed(static_cast<const T *>(x), static_cast<uint32_t>(N));
  }
  /** Feed the N samples of x. */
  template <typename T, std::size_t N>
  void feed(const std::array<T, N> &x) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    feed(x.data(), static_cast<uint32_t>(N));
  }
#if __cplusplus >= 202002L
  /** Feed the samples of x. */
  template <typename T, std::size_t E>
  void feed(std::span<const T, E> x) noexcept {
    FX_ASSERT(x.size() <= UINT32_MAX);
    feed(x.data(), static_cast<uint32_t>(x.size()));
  }
#endif

  /** Clear the state for a new block. */
  void reset() noexcept { fd_goertzel_reset(&g_); }
  /** The DFT term over the inputs since construction or reset, in state
   * units, from fd_goertzel_dft(). */
  void dft(int64_t &re, int64_t &im) const noexcept {
    fd_goertzel_dft(&g_, &re, &im);
  }
  /** Squared magnitude of dft(), saturated. */
  uint64_t power() const noexcept { return fd_goertzel_power(&g_); }

  /** The C state, for the `fd_goertzel_*` functions. */
  FD_Goertzel &c() noexcept { return g_; }
  /** The C state, for the `fd_goertzel_*` functions. */
  const FD_Goertzel &c() const noexcept { return g_; }

private:
  FD_Goertzel g_;
};

/** Sine and cosine of a 32-bit phase accumulator over `fd_nco_*`. */
class Nco {
public:
  /** An NCO at phase, stepping by inc, with inc growing by dinc a sample. */
  Nco(uint32_t phase, uint32_t inc, int32_t dinc = 0) noexcept {
    fd_nco_init(&o_, phase, inc, dinc);
  }

  /** n q15 samples; s or c may be null. */
  void generate(fm_q15 *s, fm_q15 *c, uint32_t n) noexcept {
    fd_nco_q15(&o_, s, c, n);
  }
  /** n q31 samples, within 1.11 LSB; s or c may be null. */
  void generate(fm_q31 *s, fm_q31 *c, uint32_t n) noexcept {
    fd_nco_q31(&o_, s, c, n);
  }
  /** N samples of sine and cosine. */
  template <typename T, std::size_t N>
  void generate(T (&s)[N], T (&c)[N]) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    generate(static_cast<T *>(s), static_cast<T *>(c),
             static_cast<uint32_t>(N));
  }
  /** N samples of sine and cosine. */
  template <typename T, std::size_t N>
  void generate(std::array<T, N> &s, std::array<T, N> &c) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    generate(s.data(), c.data(), static_cast<uint32_t>(N));
  }
#if __cplusplus >= 202002L
  /** Sine and cosine into s and c; either may be empty, else they match. */
  template <typename T, std::size_t E1, std::size_t E2>
  void generate(std::span<T, E1> s, std::span<T, E2> c) noexcept {
    const std::size_t n = s.empty() ? c.size() : s.size();
    FX_ASSERT(n <= UINT32_MAX && (s.empty() || s.size() == n) &&
              (c.empty() || c.size() == n));
    generate(s.empty() ? nullptr : s.data(), c.empty() ? nullptr : c.data(),
             static_cast<uint32_t>(n));
  }
#endif

  /** n q15 samples of $e^(j phase)$ as (cos, sin) pairs. */
  void cplx(fd_cq15 *y, uint32_t n) noexcept { fd_nco_cplx_q15(&o_, y, n); }
  /** n q31 samples of $e^(j phase)$ as (cos, sin) pairs, within 1.11 LSB. */
  void cplx(fd_cq31 *y, uint32_t n) noexcept { fd_nco_cplx_q31(&o_, y, n); }
  /** N samples of $e^(j phase)$. */
  template <typename T, std::size_t N> void cplx(T (&y)[N]) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    cplx(static_cast<T *>(y), static_cast<uint32_t>(N));
  }
  /** N samples of $e^(j phase)$. */
  template <typename T, std::size_t N> void cplx(std::array<T, N> &y) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    cplx(y.data(), static_cast<uint32_t>(N));
  }
#if __cplusplus >= 202002L
  /** The samples of $e^(j phase)$ that fit y. */
  template <typename T, std::size_t E> void cplx(std::span<T, E> y) noexcept {
    FX_ASSERT(y.size() <= UINT32_MAX);
    cplx(y.data(), static_cast<uint32_t>(y.size()));
  }
#endif

  /** The C state, whose fields are public in fd_tone.h. */
  FD_Nco &c() noexcept { return o_; }
  /** The C state, whose fields are public in fd_tone.h. */
  const FD_Nco &c() const noexcept { return o_; }

private:
  FD_Nco o_;
};

/** Recursive oscillator over `fd_osc_*`. */
class Osc {
public:
  /** An oscillator at phase, stepping by inc. */
  Osc(uint32_t phase, uint32_t inc) noexcept { fd_osc_init(&o_, phase, inc); }

  /** n q15 samples; s or c may be null. */
  void generate(fm_q15 *s, fm_q15 *c, uint32_t n) noexcept {
    fd_osc_q15(&o_, s, c, n);
  }
  /** n q31 samples; s or c may be null. */
  void generate(fm_q31 *s, fm_q31 *c, uint32_t n) noexcept {
    fd_osc_q31(&o_, s, c, n);
  }
  /** N samples of sine and cosine. */
  template <typename T, std::size_t N>
  void generate(T (&s)[N], T (&c)[N]) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    generate(static_cast<T *>(s), static_cast<T *>(c),
             static_cast<uint32_t>(N));
  }
  /** N samples of sine and cosine. */
  template <typename T, std::size_t N>
  void generate(std::array<T, N> &s, std::array<T, N> &c) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    generate(s.data(), c.data(), static_cast<uint32_t>(N));
  }
#if __cplusplus >= 202002L
  /** Sine and cosine into s and c; either may be empty, else they match. */
  template <typename T, std::size_t E1, std::size_t E2>
  void generate(std::span<T, E1> s, std::span<T, E2> c) noexcept {
    const std::size_t n = s.empty() ? c.size() : s.size();
    FX_ASSERT(n <= UINT32_MAX && (s.empty() || s.size() == n) &&
              (c.empty() || c.size() == n));
    generate(s.empty() ? nullptr : s.data(), c.empty() ? nullptr : c.data(),
             static_cast<uint32_t>(n));
  }
#endif

  /** The C state, for the `fd_osc_*` functions. */
  FD_Osc &c() noexcept { return o_; }
  /** The C state, for the `fd_osc_*` functions. */
  const FD_Osc &c() const noexcept { return o_; }

private:
  FD_Osc o_;
};

} // namespace flexlib::dsp

#endif // FLEXLIB_DSP_TONE_HPP
