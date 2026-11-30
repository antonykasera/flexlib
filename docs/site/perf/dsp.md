# flexdsp

Cycle counts for flexdsp and its baselines, one table per header, then the
errors. The board, build and method are on the [overview](index.md).

## Vectors

[`fd_vec.h`](../api/dsp/fd_vec.md)

:::{bench-rows} fd_vec.h
arm_add_
arm_mult_
arm_scale_
arm_shift_
arm_offset_
arm_negate_
arm_abs_
arm_clip_
arm_fill_
arm_copy_
memcpy 128 B
arm_q31_to_q15
arm_q15_to_float
arm_float_to_q15
arm_mean_
arm_dot_prod_
arm_power_
arm_rms_
arm_var_
arm_std_
arm_max_
arm_absmax_
!arm_max_pool
arm_cmplx_
:::

## FIR filters

[`fd_fir.h`](../api/dsp/fd_fir.md)

:::{bench-rows} fd_fir.h
arm_fir_q15
arm_fir_q31
arm_fir_fast_
arm_fir_f32
arm_fir_decimate_
arm_fir_interpolate_q15 by 4
:::

## Biquads

[`fd_biquad.h`](../api/dsp/fd_biquad.md)

:::{bench-rows} fd_biquad.h
arm_biquad_
:::

## Small filters

[`fd_filt.h`](../api/dsp/fd_filt.md)

:::{bench-rows} fd_filt.h
:::

## Windows

[`fd_window.h`](../api/dsp/fd_window.md)

:::{bench-rows} fd_window.h
arm_hanning_
:::

## Tones

[`fd_tone.h`](../api/dsp/fd_tone.md)

:::{bench-rows} fd_tone.h
:::

## Noise

[`fd_noise.h`](../api/dsp/fd_noise.md)

:::{bench-rows} fd_noise.h
:::

## FFT

[`fd_fft.h`](../api/dsp/fd_fft.md)

:::{bench-rows} fd_fft.h
arm_cfft_
arm_rfft_
:::

## Correlation

[`fd_corr.h`](../api/dsp/fd_corr.md)

:::{bench-rows} fd_corr.h
arm_conv_
arm_correlate_
arm_levinson_
:::

## LMS

[`fd_lms.h`](../api/dsp/fd_lms.md)

:::{bench-rows} fd_lms.h
arm_lms_
:::

## Block floating point

The conversions between float blocks and q31 at one exponent that the float
forms run on. They are internal to flexdsp.

:::{bench-rows}
fd_bfp_
:::

## Resampling

[`fd_resample.h`](../api/dsp/fd_resample.md)

:::{bench-rows} fd_resample.h
arm_fir_interpolate_q15 by 3
arm_fir_interpolate_q31 by 3
:::

## Audio features

[`fd_mfcc.h`](../api/dsp/fd_mfcc.md)

:::{bench-rows} fd_mfcc.h
MFCC frame
arm_mfcc_q15
:::

## Accuracy

These errors come from host runs against a `double` or exact reference. They
are in LSB of each function's output format, or in ULP for float. Bias is the
mean signed error. CMSIS-DSP is built from the same sources as on the bench,
with its default flags.

:::{accuracy-rows} flexdsp
:::

The transforms are measured as signal-to-noise ratios.

:::{accuracy-rows} flexdsp transforms
:::
