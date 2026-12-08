/**
 * @file fd_fft.h
 * @brief Complex and real FFTs in q15 / q31, block floating point
 *
 * The transforms work in place and return an exponent e: the result is
 * $x[k] 2^e$ in integer units. Each stage scales by what its growth needs and
 * rounds its exact result once (to nearest, ties down); no value saturates or
 * wraps. An all-zero block gives zeros and $e = 0$.
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FD_FFT_H
#define FD_FFT_H

#include "fd_types.h"
#include "fm_fixed.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name Transform size
 * @{
 */

#ifndef FD_FFT_MAX
/** Largest transform, a power of two from 4 to 4096. Up to 1024 the
 * twiddles come from flexmath's sine table; 2048 and 4096 add a 4 KB table. */
#define FD_FFT_MAX 1024U
#endif

/** @} */

/**
 * @name Complex transforms
 * @{
 */

/** Complex FFT, n a power of two from 2 to `FD_FFT_MAX`. */
int32_t fd_cfft_q15(fd_cq15 *x, uint32_t n);
/** Complex FFT, n a power of two from 2 to `FD_FFT_MAX`. */
int32_t fd_cfft_q31(fd_cq31 *x, uint32_t n);

/** Inverse of fd_cfft_q15(), $1/n$ included: the signal is $x[k] 2^e$. */
int32_t fd_icfft_q15(fd_cq15 *x, uint32_t n);
/** Inverse of fd_cfft_q31(), $1/n$ included: the signal is $x[k] 2^e$. */
int32_t fd_icfft_q31(fd_cq31 *x, uint32_t n);

/** @} */

/**
 * @name Real transforms
 * @{
 */

/** n real samples, n a power of two from 4 to `FD_FFT_MAX`, 4-byte aligned,
 * to the $n/2 + 1$ bins: $x[0] = Re X[0]$, $x[1] = Re X[n/2]$, then
 * $x[2k], x[2k + 1] = X[k]$. */
int32_t fd_rfft_q15(fm_q15 *x, uint32_t n);
/** n real samples, n a power of two from 4 to `FD_FFT_MAX`, to the $n/2 + 1$
 * bins in the fd_rfft_q15() layout. */
int32_t fd_rfft_q31(fm_q31 *x, uint32_t n);

/** Inverse of fd_rfft_q15() from its layout, $1/n$ included: the signal is
 * $x[j] 2^e$. */
int32_t fd_irfft_q15(fm_q15 *x, uint32_t n);
/** Inverse of fd_rfft_q31() from its layout, $1/n$ included: the signal is
 * $x[j] 2^e$. */
int32_t fd_irfft_q31(fm_q31 *x, uint32_t n);

/** @} */

/**
 * @name Float
 * Without an FPU, through the q31 transforms on block floating point, with the
 * q31 copy in work, which must not overlap x. With an FPU, radix-4 in float in
 * place under the reset FPSCR (round to nearest, no flush to zero), and work is
 * not used. On full-scale noise and tones the SNR is at least 149 dB without an
 * FPU and 139 dB with one. A NaN or inf in x makes all outputs NaN.
 * @{
 */

/** fd_cfft_q31() on floats, unscaled; work: n values. */
void fd_cfft_f32(fd_cf32 *x, uint32_t n, fd_cq31 *work);
/** fd_icfft_q31() on floats, $1/n$ included; work: n values. */
void fd_icfft_f32(fd_cf32 *x, uint32_t n, fd_cq31 *work);
/** fd_rfft_q31() on floats, its layout; work: n values. */
void fd_rfft_f32(float *x, uint32_t n, fm_q31 *work);
/** fd_irfft_q31() on floats, $1/n$ included; work: n values. */
void fd_irfft_f32(float *x, uint32_t n, fm_q31 *work);

/** @} */

/**
 * @name Scaling and levels
 * @{
 */

/** Move n bins from exponent e to exponent to, rounded (ties up) and
 * saturated; $to = log2 n$ gives $X / n$, the fixed scaling of CMSIS-DSP. */
void fd_fft_rescale_q15(fd_cq15 *x, uint32_t n, int32_t e, int32_t to);
/** Move n bins from exponent e to exponent to, rounded (ties up) and
 * saturated; $to = log2 n$ gives $X / n$, the fixed scaling of CMSIS-DSP. */
void fd_fft_rescale_q31(fd_cq31 *x, uint32_t n, int32_t e, int32_t to);

/** $10 log10 |x 2^e|^2$ in Q16.16, 0 dB at $|X| = 1$ (full scale); a zero bin
 * gives `INT32_MIN`. */
void fd_fft_db_q15(const fd_cq15 *x, int32_t e, fm_q16 *y, uint32_t n);
/** $10 log10 |x 2^e|^2$ in Q16.16, 0 dB at $|X| = 1$ (full scale); a zero bin
 * gives `INT32_MIN`. */
void fd_fft_db_q31(const fd_cq31 *x, int32_t e, fm_q16 *y, uint32_t n);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* FD_FFT_H */
