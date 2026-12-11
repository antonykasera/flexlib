/**
 * @file mfcc.hpp
 * @brief Mel filter bank and DCT-II that own their tables, over fd_mfcc.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DSP_MFCC_HPP
#define FLEXLIB_DSP_MFCC_HPP

#include "fd_mfcc.h"
#include "flexlib/detail/block.hpp"

namespace flexlib::dsp {

/** Bands mel bands of an N-point real FFT over `fd_mel_*`, holding the band
 * tables. init() designs them. */
template <uint32_t N, uint32_t Bands> class Mel {
  static_assert(N >= 4U && (N & (N - 1U)) == 0U,
                "Mel needs a power-of-two FFT length of at least 4");
  static_assert(Bands >= 1U && Bands <= N / 2U,
                "Mel needs from 1 to N / 2 bands");

public:
  /** A filter bank that init() designs. */
  constexpr Mel() noexcept = default;

  Mel(const Mel &) = delete;
  Mel &operator=(const Mel &) = delete;

  /** Design the bands for a sample rate from 1 to 64000 Hz, between f_lo and
   * f_hi Hz. FD_ERR_RANGE when a parameter is out of range. */
  [[nodiscard]] FD_Status init(uint32_t rate, uint32_t f_lo,
                               uint32_t f_hi) noexcept {
    return fd_mel_init(&m_, cnt_, w_, N, rate, Bands, f_lo, f_hi);
  }

  /** Sum the power of fd_rfft_q15()'s bins x, exponent e, into the Bands
   * values of y without rounding. Band b is $y_b 2^r$, r the value returned. */
  int32_t process(const fm_q15 *x, int32_t e, uint64_t *y) const noexcept {
    return fd_mel_q15(&m_, x, e, y);
  }

  /** The C filter bank, for the `fd_mel_*` functions. */
  const FD_Mel &c() const noexcept { return m_; }

private:
  FD_Mel m_{};
  uint16_t cnt_[Bands + 1U]{};
  uint16_t w_[N / 2U + 1U]{};
};

/** The first K outputs of an N-point orthonormal DCT-II over `fd_dct2_*`,
 * holding its table. init() fills it. */
template <uint32_t N, uint32_t K> class Dct {
  static_assert(N >= 2U && K >= 1U && K <= N,
                "Dct needs N of at least 2 and K from 1 to N");

public:
  /** A transform that init() sets up. */
  constexpr Dct() noexcept = default;

  Dct(const Dct &) = delete;
  Dct &operator=(const Dct &) = delete;

  /** Fill the table, within 1.5 LSB. */
  [[nodiscard]] FD_Status init() noexcept {
    return fd_dct2_init(&d_, c_, N, K);
  }

  /** The K outputs from the N values of x, in x's format. The sums are
   * exact, rounded once and saturated. */
  void process(const fm_q31 *x, fm_q31 *y) const noexcept {
    fd_dct2_q31(&d_, x, y);
  }
  /** process() from the N values of x into the K values of y. */
  void process(const std::array<fm_q31, N> &x,
               std::array<fm_q31, K> &y) const noexcept {
    fd_dct2_q31(&d_, x.data(), y.data());
  }

  /** The C transform, for the `fd_dct2_*` functions. */
  const FD_Dct &c() const noexcept { return d_; }

private:
  FD_Dct d_{};
  fm_q31 c_[N * K]{};
};

} // namespace flexlib::dsp

#endif // FLEXLIB_DSP_MFCC_HPP
