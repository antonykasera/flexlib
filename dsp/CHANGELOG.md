# flexdsp changelog

## 0.13.0 (2026-12-24)

- The one-pole smoother and the DC blocker settle to the exact final value for a constant input, which changes their q15 and q31 outputs. `fd_onepole_q31` takes 18% more cycles on a Cortex-M3.
- `fd_biquad_quantize_q15` and `fd_biquad_quantize_q31` return `FD_ERR_GAIN` when rounding changes the response of a section by more than about 10% of its peak. Code that gets this error with q15 coefficients should use q31.
- `fd_biquad_design` returns `FD_ERR_RANGE` for an infinite Q, and for a gain that is infinite or NaN.
- The FIR, biquad, resampling and half-band functions assert that their filter has been initialised. A call on a C++ object before `init()` crashed or left the output unwritten.

## 0.12.0 (2026-12-23)

- An interpolator's state passed to `fd_halfband_decim_*` compiled and read outside its buffer. The decimator and interpolator now take `FD_HalfbandDecimQ15` and `FD_HalfbandInterpQ15` (and the q31 forms) with their own resets, and code using `FD_HalfbandQ15`, `FD_HalfbandQ31` or `fd_halfband_reset_*` must be updated.
- `fd_lms_init_q15` and `fd_lms_init_q31` now take `(f, w, ntaps, mu, mode, state, state_len)`, with the step size and mode ahead of the history buffer. Calls in the old order must be reordered, and GCC 14 rejects them (older versions warn).
- `fd_cfft_f32`, `fd_icfft_f32`, `fd_rfft_f32` and `fd_irfft_f32` check the input for NaN and inf during their first pass over it, not in a pass of its own. On a Cortex-M33 they take 2 to 3% fewer cycles, with identical outputs.
- `fd_biquad_f32` runs its sections inline and checks for NaN and inf in the last section instead of a second pass over the block. Four sections take 10% fewer cycles on a Cortex-M33, and the outputs do not change.
- `fd_fir_f32` on the FPU computes eight outputs at a time, up from four, with the sums in the same order. On a Cortex-M33, 32 taps over 64 samples take 12% fewer cycles.
- `fd_halfband_interp_q15` multiplies tap pairs with SMLADX on cores with the DSP extension, with identical outputs. A 31-tap filter over 64 inputs takes 22% fewer cycles on a Cortex-M33.

## 0.11.0 (2026-12-17)

- `fd_fir_decim_reset_*`, `fd_fir_interp_reset_*`, `fd_dcblock_reset_*` and `fd_movavg_reset_*` clear the history. `fd_onepole_reset_*` restarts from a given output.

## 0.10.1 (2026-12-12)

- On a Cortex-M33, `fd_fir_q31` with 32 taps takes 7% fewer cycles, with the same results. On a Cortex-M3, `fd_autocorr_q31` and `fd_conv_q31` with both inputs at full scale take 4% more.

## 0.10.0 (2026-12-09)

- `fd_shift_q15` works on two values at a time on cores with the DSP extension, with the same results. On a Cortex-M33 a block of 64 takes 30% fewer cycles.
- `fd_q31_to_q15` converts two values at a time on cores with the DSP extension, with the same results. On a Cortex-M33 a block of 64 takes 19% fewer cycles.
- `fd_rms_q15`, `fd_var_q15` and `fd_std_q15` round in 64-bit instead of 128-bit arithmetic for blocks of up to 32768 values, with the same results. On a Cortex-M33 `fd_var_q15` on 64 values takes 49% fewer cycles.
- `fd_power_q31`, `fd_rms_q31`, `fd_var_q31` and `fd_std_q31` add the squares two at a time in 64 bits, with the same results. On a Cortex-M33 `fd_rms_q31`, which also rounds its square root in 64-bit arithmetic, takes 27% fewer cycles on 64 values.

## 0.9.0 (2026-12-08)

- The design functions, the Kaiser, Gauss and Tukey windows and `fd_onepole_coef_q15` / `fd_onepole_coef_q31` give the same coefficients with `-ffp-contract=fast`, the default of GNU C modes. On cores with an FPU, the compiler fused their multiply-adds and changed the coefficients.
- `FD_ERR_GAIN` is removed, because the FIR filters and biquads pick a wider sum instead of failing on a large gain. Code that names it must drop it, and `FD_ERR_UNSTABLE` and `FD_ERR_RANGE` keep their values.

## 0.8.1 (2026-12-08)

- The headers declare C linkage when compiled as C++. `fd_types.h` failed to compile as C++ because of its C11 static asserts.

## 0.8.0 (2026-12-08)

- `fd_add_q15`, `fd_sub_q15`, `fd_offset_q15` and `fd_negate_q15` use QADD16 and QSUB16 on cores with the DSP extension, with the same results. On a Cortex-M33 `fd_add_q15` over 64 values takes 54% fewer cycles.
- `fd_sum_q15`, `fd_dot_q15` and `fd_power_q15` add two products in one instruction on cores with the DSP extension, with the same results, and the q15 mean, variance, deviation and RMS use them. On a Cortex-M33 `fd_dot_q15` over 64 values takes 44% fewer cycles.
- `fd_cmag2_q15` and `fd_cdot_q15` use SMUAD, SMLSLD and SMLALDX on cores with the DSP extension, with the same results. On a Cortex-M33 `fd_cdot_q15` over 64 values takes 58% fewer cycles.
- `fd_fir_q15` with sum |h| < 2 takes two taps an instruction on cores with the DSP extension, with the same results. On a Cortex-M33 32 taps over 64 samples take 23% fewer cycles.
- The q15 FIR, convolution, correlation and autocorrelation with 64-bit sums take two taps an instruction on cores with the DSP extension, with the same results. On a Cortex-M33 `fd_corr_q15` over 256 x 256 at all lags takes 42% fewer cycles.
- `fd_cmul_q15` uses SMUSD and SMUADX on cores with the DSP extension, with the same results. On a Cortex-M33 64 values take 24% fewer cycles.
- `fd_biquad_q15` sections with sum |c| < 4 take two products an instruction on cores with the DSP extension, with the same results. On a Cortex-M33 a cascade of 4 sections takes 28% fewer cycles.

## 0.7.0 (2026-12-05)

- `fd_dot_f32`, `fd_power_f32`, `fd_sum_f32`, `fd_mean_f32` and `fd_rms_f32` use the FPU on cores that have one, within the bounds in `fd_vec.h`. On a Cortex-M33 `fd_dot_f32` over 64 values takes 89% fewer cycles.
- `fd_fir_f32` and `fd_fir_sample_f32` use the FPU on cores that have one, within the bound in `fd_fir.h`. On a Cortex-M33 a 32-tap filter takes 25% fewer cycles.
- `fd_biquad_f32` uses the FPU on cores that have one, within the bound in `fd_biquad.h`. On a Cortex-M33 a cascade of 4 sections takes 87% fewer cycles.
- `fd_cfft_f32`, `fd_icfft_f32`, `fd_rfft_f32` and `fd_irfft_f32` use the FPU on cores that have one, with the SNR stated in `fd_fft.h`. On a Cortex-M33 a 256-point `fd_cfft_f32` takes 68% fewer cycles.
- `fd_conv_f32`, `fd_conv_part_f32` and `fd_corr_f32` use the FPU on cores that have one, within the bound in `fd_corr.h`. On a Cortex-M33 a 64 x 64 convolution takes 40% fewer cycles.

## 0.6.0 (2026-11-23)

- `fd_mfcc.h`: mel filter banks (`fd_mel_init`, `fd_mel_q15`), natural logs in Q16.16 (`fd_log_q16`) and the orthonormal DCT-II (`fd_dct2_init`, `fd_dct2_q31`), all integer. A 512-sample MFCC frame takes 60,247 cycles on the Cortex-M3 against 199,630 for `arm_mfcc_q15`.

## 0.5.0 (2026-11-21)

- `fd_conv_f32`, `fd_conv_part_f32`, `fd_corr_f32`: float convolution and correlation on the q31 kernels (block floating point, one rounding per output). 7.7-8.2x faster than `arm_conv_f32` / `arm_correlate_f32` in soft float on the Cortex-M3. More accurate than soft float on white noise, less on inputs that span more than about 40 dB.

## 0.4.0 (2026-11-21)

- `fd_lms_reset_q15` / `_q31` clear the history and keep the weights; `fd_lms_set_mu_q15` / `_q31` change the step size.
- `fd_biquad_f32`: float DF1 cascades, with the exact sum of a section rounded once, in about half the cycles of `arm_biquad_cascade_df2T_f32` in soft float.
- Float element-wise operations: `fd_add_f32`, `fd_sub_f32`, `fd_mul_f32`, `fd_scale_f32`, `fd_offset_f32`, `fd_negate_f32`, `fd_abs_f32`, `fd_clip_f32`, `fd_fill_f32`, `fd_copy_f32`.
- `fd_cfft_f32`, `fd_icfft_f32`, `fd_rfft_f32`, `fd_irfft_f32`: float FFTs through the q31 transforms, about 12 dB more SNR than `arm_cfft_f32` and 4.9-5.6x faster in soft float.
- `fd_dot_f32`, `fd_power_f32`, `fd_sum_f32`, `fd_mean_f32`, `fd_rms_f32`: exact sums before one rounding.
- `fd_fir_f32` / `fd_fir_sample_f32`: float FIR filters on the q31 kernel (block floating point, one rounding per output). 7.9x faster than `arm_fir_f32` in soft float on the Cortex-M3, and more accurate on signals within 42 dB.

## 0.3.0 (2026-11-12)

- Licensed under Apache-2.0 (was MIT; earlier releases are granted under Apache-2.0 too).
- `fd_cfft_q31` / `fd_rfft_q31` and their inverses: faster stages without twiddles (5-6%). Results unchanged.
- `fd_irfft_q15` / `_q31`: one pass fewer (3-4% faster). Results change in the last bit, within the same bound.
- `fd_corr.h`: convolution (`fd_conv_q15` / `_q31`, and `fd_conv_part_*` for a range of outputs), correlation over a chosen range of lags (`fd_corr_q15` / `_q31`), autocorrelation with a block exponent (`fd_autocorr_q15` / `_q31`), the peak of a block refined to a fraction of a sample (`fd_peak_q15` / `_q31`), Levinson-Durbin (`fd_levinson_q31`), and correlation through q15 FFTs (`fd_corr_fft_q15`). The direct functions round the exact sum once per output.
- `fd_lms.h`: LMS adaptive filters in q15 / q31, plain, normalised and sign-error, with 32-bit weights and exact output sums.
- `fd_resample.h`: rational resampling by l / m over polyphase branches (`fd_resample_q15` / `_q31`, computing the kept outputs, identical to interpolating by l and keeping one output in m), half-band decimators and interpolators by 2 (`fd_halfband_decim_*`, `fd_halfband_interp_*`, the zero taps skipped and the centre exact), and a CIC decimator (`fd_cic_decim_q15` / `_q31`, orders 1-6, exact in wrapping 32- or 64-bit registers, q31 out), with design helpers (`fd_resample_design`, `fd_halfband_design`, `fd_cic_comp_design`).

## 0.2.0 (2026-11-11)

- `fd_fft.h`: complex FFTs (`fd_cfft_q15` / `_q31`, power-of-two lengths from 2 to `FD_FFT_MAX`), real FFTs (`fd_rfft_q15` / `_q31`, packed n/2 bins in place) and their inverses. Radix-4 with block floating point. The stages scale by the block's headroom and round the exact result once, without saturation or wrap-around, and the result's exponent is returned. `fd_fft_rescale_q15` / `_q31` convert to a given exponent (CMSIS-DSP's X / n among them), `fd_fft_db_q15` / `_q31` give power in dB with the exponent folded in.
- `FD_FFT_MAX` (default 1024): 2048 and 4096 add a 4 KB table; up to 1024 the twiddles come from flexmath's sine table.
- `fd_headroom_q15` / `_q31`: the spare sign bits of a block.

## 0.1.1 (2026-11-11)

- `fd_biquad_q15` / `_q31`: faster sections whose coefficients sum to 4 or more (shelves, peaks). Results unchanged.

## 0.1.0 (2026-11-11)

First release.

- `flexdsp.mk`, and `dsp` in `FLEXLIB_LIBS`.
- `fd_types.h`: complex sample types `fd_cq15`, `fd_cq31`, `fd_cf32`, `FD_Status`, `FD_Window`, `FD_Band`.
- `fd_vec.h`: q15 / q31 block arithmetic (add, sub, mul, scale, shift, offset, negate, abs, clip, fill, copy), conversions (q7, q15, q31, float), dB, statistics (sum, mean, dot, power, rms, var, std, min, max, absmax) and complex vectors (multiply, conjugate, magnitude, power, dot, interleave). Results are within 0.5 LSB except dB, and the statistics use exact sums.
- `fd_fir.h`: FIR filters, decimators and polyphase interpolators in q15 / q31 (exact sums rounded once, with no restriction on the coefficients), windowed-sinc design (lowpass, highpass, bandpass, bandstop; eight windows), quantisation and gain helpers.
- `fd_biquad.h`: DF1 biquad cascades in q15 / q31 (exact section sums rounded once, with no restriction on the coefficients, and optional first-order error feedback for q31), RBJ design (lowpass, highpass, bandpass, notch, peak, shelves, allpass) with low-frequency poles kept exact, Butterworth cascades, quantisation with a stability check.
- `fd_filt.h`: DC blocker, one-pole smoother, moving average (exact running sum), median of 3 and 5.
- `fd_window.h`: windows of arbitrary length, symmetric or periodic (rectangular, Hann, Hamming, Blackman, Blackman-Harris, Nuttall, flat-top, Bartlett; Kaiser, Gaussian, Tukey), and their coherent and power gains.
- `fd_tone.h`: Goertzel single-bin detection, NCO (sin / cos of a 32-bit phase, chirps, complex output), recursive oscillator.
- `fd_noise.h`: uniform, Gaussian (Box-Muller) and triangular (dither) noise.
