# Filtering

Suppose an ADC samples at 8 kHz and the signal you care about sits below
800 Hz. A lowpass filter keeps that band and cuts the noise above it.

flexdsp has two kinds of lowpass. A FIR filter from `fd_fir.h` has a linear
phase and a fixed number of taps. A biquad cascade from `fd_biquad.h` reaches
a steep cutoff with fewer coefficients. For spikes and slow drift,
`fd_filt.h` has smaller filters.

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

The input alternates between 0 and 16384. It is two signals added together.
One is a DC level of 8192. The other is a tone of the same height at half
the sample rate, the fastest change a sampled signal can make.

The coefficients come from {c:func}`fd_fir_design`, which computes a
windowed sinc in float. {c:func}`fd_fir_quantize_q15` rounds them to q15.

With its cutoff at 0.1 cycles per sample, the filter should keep the DC
level and block the tone. The last two outputs are 8196 and 8187, close to
8192.

The small swing between them is the part of the tone the filter lets
through. It measures 4.5 LSB, about 65 dB below the input.

Each output is the exact sum of its products, rounded once and saturated,
with no restriction on the coefficients. The filter keeps its history in a
state buffer sized with `FD_FIR_STATE_LEN(ntaps, chunk)`.
[State, buffers and aliasing](state.md) explains the sizing.

The same header has decimators and interpolators, which change the sample
rate by a whole factor while they filter. {c:func}`fd_fir_f32` filters
`float` samples on block floating point, described in
[Block floating point](../design/block-floating-point.md).

## A biquad lowpass

This example designs a 4th-order Butterworth lowpass at 0.01 cycles per
sample, as two biquad sections. It then feeds the filter a step to 0.5:

```{literalinclude} ../examples/fd_biquad.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_biquad.out
:language: text
```

{c:func}`fd_biquad_butter` designs the sections in float, and
{c:func}`fd_biquad_quantize_q31` rounds their coefficients to Q2.30. The
coefficients fit without scaling, and `bshift` is 0.

After 1000 samples, the output sits 541 LSB below the step, about 5 parts in
$10^7$. The rounded coefficients move the filter's gain at DC by that much.

Each section's output is its exact sum, rounded once, with no restriction on
the coefficients. The sections use the coefficient order and signs of
CMSIS-DSP.

{c:func}`fd_biquad_q15` runs the same cascade on q15 samples, and
{c:func}`fd_biquad_f32` on `float`. {c:func}`fd_biquad_init_ef_q31` adds
first-order error feedback to a q31 cascade, which moves its rounding noise
away from DC.

## Spikes and slow drift

A sensor reading with an occasional spike needs a median before it is
averaged. This example removes one spike with a median of 5, then averages
the last 4 values:

```{literalinclude} ../examples/fd_filt.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_filt.out
:language: text
```

Sample 17 is a spike at 32767. Its four neighbours are 1003, 1000, 1002 and
1003. {c:func}`fd_median5` picks 1003 from the five values.

The moving average of the filtered readings then stays at or below 1002.

## See also

| Page | Contents |
|---|---|
| [`fd_fir.h`](../api/dsp/fd_fir.md) | decimators, interpolators, float filters and FIR design |
| [`fd_biquad.h`](../api/dsp/fd_biquad.md) | section shapes, Butterworth cascades and the float form |
| [`fd_filt.h`](../api/dsp/fd_filt.md) | the DC blocker, the one-pole smoother and the medians |
| [flexdsp performance](../perf/dsp.md) | cycle counts |
