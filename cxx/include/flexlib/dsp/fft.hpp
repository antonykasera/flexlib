/**
 * @file fft.hpp
 * @brief Float FFTs that own their work buffer, over fd_fft.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DSP_FFT_HPP
#define FLEXLIB_DSP_FFT_HPP

#include "fd_fft.h"
#include "flexlib/detail/block.hpp"

namespace flexlib::detail {

/** The q31 work buffer of the float FFTs, empty on FPU builds, which do not
 * use it. */
template <typename W, uint32_t N> struct FftWork {
  W w[N];
  W *get() noexcept { return w; }
};

template <typename W> struct FftWork<W, 0U> {
  W *get() noexcept { return nullptr; }
};

} // namespace flexlib::detail

namespace flexlib::dsp {

/** N-point complex float FFT over `fd_cfft_f32` and `fd_icfft_f32`, in place,
 * holding the work buffer of non-FPU builds. */
template <uint32_t N> class CfftF32 {
  static_assert(N >= 2U && N <= FD_FFT_MAX && (N & (N - 1U)) == 0U,
                "CfftF32 needs a power of two from 2 to FD_FFT_MAX");

public:
  /** Transform the N values of x, unscaled. */
  void forward(fd_cf32 *x) noexcept { fd_cfft_f32(x, N, work_.get()); }
  /** Inverse transform of the N values of x, $1/N$ included. */
  void inverse(fd_cf32 *x) noexcept { fd_icfft_f32(x, N, work_.get()); }
  /** forward() on a std::array. */
  void forward(std::array<fd_cf32, N> &x) noexcept { forward(x.data()); }
  /** inverse() on a std::array. */
  void inverse(std::array<fd_cf32, N> &x) noexcept { inverse(x.data()); }

private:
  detail::FftWork<fd_cq31, FX_FPU_PATH ? 0U : N> work_;
};

/** N-point real float FFT over `fd_rfft_f32` and `fd_irfft_f32`, in place in
 * the fd_rfft_q15() layout, holding the work buffer of non-FPU builds. */
template <uint32_t N> class RfftF32 {
  static_assert(N >= 4U && N <= FD_FFT_MAX && (N & (N - 1U)) == 0U,
                "RfftF32 needs a power of two from 4 to FD_FFT_MAX");

public:
  /** Transform the N samples of x into its $N/2 + 1$ bins. */
  void forward(float *x) noexcept { fd_rfft_f32(x, N, work_.get()); }
  /** Inverse transform from the bins in x, $1/N$ included. */
  void inverse(float *x) noexcept { fd_irfft_f32(x, N, work_.get()); }
  /** forward() on a std::array. */
  void forward(std::array<float, N> &x) noexcept { forward(x.data()); }
  /** inverse() on a std::array. */
  void inverse(std::array<float, N> &x) noexcept { inverse(x.data()); }

private:
  detail::FftWork<fm_q31, FX_FPU_PATH ? 0U : N> work_;
};

} // namespace flexlib::dsp

#endif // FLEXLIB_DSP_FFT_HPP
