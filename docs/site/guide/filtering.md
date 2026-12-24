# Filtering

An ADC sampling at 8 kHz hears everything up to 4 kHz, wanted or not. When
the signal you care about sits below 800 Hz, a lowpass keeps that band and
lets the rest go.

flexdsp offers two. A FIR filter from `fd_fir.h` has linear phase. A biquad
cascade from `fd_biquad.h` reaches a steep cutoff with fewer coefficients.
For spikes and slow drift, `fd_filt.h` has smaller tools.

## A FIR lowpass

This example designs a 31-tap lowpass at 0.1 cycles per sample, which is
800 Hz at an 8 kHz rate. It then filters a test signal:

```{literalinclude} ../examples/fd_fir.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_fir.out
:language: text
```

The input flips between 0 and 16384. That is a DC level of 8192 plus a tone
at half the sample rate, the fastest a sampled signal can change. A lowpass
at 0.1 cycles per sample should keep the first and block the second.

It nearly does. The last two outputs are 8196 and 8187, and that small swing
is all that is left of the tone, 4.5 LSB or about 65 dB down.

{c:func}`fd_fir_design` computes the coefficients as a windowed sinc in
float, and {c:func}`fd_fir_quantize_q15` rounds them to q15. Each output is
the exact sum of its products, rounded once and saturated, whatever the
coefficients. The state buffer is sized with `FD_FIR_STATE_LEN(ntaps, chunk)`,
as [State, buffers and aliasing](state.md) explains.

The same header has decimators and interpolators, which change the rate by a
whole factor while they filter. {c:func}`fd_fir_f32` filters `float` samples
on [block floating point](../design/block-floating-point.md).

## A biquad lowpass

A biquad cascade gets a steep slope out of a handful of coefficients. This
example builds a 4th-order Butterworth lowpass at 0.01 cycles per sample from
two sections and feeds it a step to 0.5:

```{literalinclude} ../examples/fd_biquad.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_biquad.out
:language: text
```

{c:func}`fd_biquad_butter` designs the sections in float, and
{c:func}`fd_biquad_quantize_q31` rounds them to Q2.30, where they fit without
scaling (`bshift` is 0).

After 1000 samples the output sits 541 LSB short of the step, about 5 parts
in $10^7$. The gap comes from the rounded coefficients, which nudge the gain
at DC. Each section's output is its exact sum, rounded once, whatever the
coefficients. The coefficient order and signs match CMSIS-DSP.

{c:func}`fd_biquad_q15` and {c:func}`fd_biquad_f32` run the same cascade on
q15 and `float` samples. {c:func}`fd_biquad_init_ef_q31` adds first-order
error feedback to a q31 cascade and moves its rounding noise away from DC.

Low corners need q31. At a 48 kHz sample rate, a lowpass at 100 Hz has a
coefficient of 0.00004, and one step of Q2.14 is 0.00006.
{c:func}`fd_biquad_quantize_q15` returns an error when rounding makes a section
unstable or changes its response by more than about 10%. Most lowpass and
highpass corners below 0.004 cycles per sample (192 Hz here) give one of these
errors. Check the status before you run the filter.

## Spikes and slow drift

An average treats a spike as data and smears it over the next few readings.
A median throws it out first. This example takes a median of 5, then
averages the last 4 values:

```{literalinclude} ../examples/fd_filt.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_filt.out
:language: text
```

Sample 17 is a spike at 32767 among neighbours of 1000 to 1003.
{c:func}`fd_median5` picks 1003, and the moving average of the cleaned
readings stays at or below 1002.

## See also

| Page | Contents |
|---|---|
| [`fd_fir.h`](../api/dsp/fd_fir.md) | decimators, interpolators, float filters and FIR design |
| [`fd_biquad.h`](../api/dsp/fd_biquad.md) | section shapes, Butterworth cascades and the float form |
| [`fd_filt.h`](../api/dsp/fd_filt.md) | the DC blocker, the one-pole smoother and the medians |
| [flexdsp performance](../perf/dsp.md) | cycle counts |
