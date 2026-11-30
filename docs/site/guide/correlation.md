# Correlation, adaptive filters and resampling

Suppose two microphones pick up the same sound, and you want the delay
between them. Correlation finds it. When a signal passes through an unknown
system, an adaptive filter can learn that system from its input and output.
When two parts of a design run at different sample rates, a resampler
connects them.

These live in `fd_corr.h`, `fd_lms.h` and `fd_resample.h`.

## Finding a delay

This example builds a noise burst `b` and a copy of it, `a`, delayed by
37.25 samples. It then correlates the two over lags 0 to 63:

```{literalinclude} ../examples/fd_corr.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_corr.out
:language: text
```

The copy mixes the burst delayed by 37 and by 38 samples, in the ratio 3 to
1, which places it at 37.25. {c:func}`fd_corr_q15` computes the correlation
at each lag as an exact sum, scaled by $2^-8$ and rounded once.

The shift of 8 is $log2$ of 256, the length of the shorter input. With that
shift the sums cannot saturate.

{c:func}`fd_peak_q15` finds the largest lag. It then fits a parabola through
that lag and its two neighbours. The vertex lands at 37.11. A parabola through three
points of a correlation peak gives an estimate between the samples, and its
error depends on the shape of the peak.

## Learning an unknown system

This example passes noise through a 4-tap system, then lets a normalised
LMS filter learn the taps from the input and the output:

```{literalinclude} ../examples/fd_lms.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_lms.out
:language: text
```

The system's taps are 0.3, -0.2, 0.1 and 0.05 in q15. After 4000 samples,
{c:func}`fd_lms_coefs_q15` returns the same four values, and the largest
difference is 0 LSB.

`FD_LMS_NORM` divides each update by the input power $x'x$, which makes the
step size independent of the signal level. The step size here is 8192, which
is 0.25 in q15.

The filter keeps its weights in Q30, in 32 bits, for both the q15 and the
q31 forms. The output it computes for each sample is the exact sum, rounded
once.

## Changing the sample rate

This example converts a constant from 32 kHz to 48 kHz, an increase of 3 / 2:

```{literalinclude} ../examples/fd_resample.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_resample.out
:language: text
```

{c:func}`fd_resample_design` builds a 48-tap lowpass, 16 taps for each of
the 3 polyphase branches. Its cutoff sits at 0.9 of the lower Nyquist
frequency, which is 14.4 kHz here. The filter has a gain of 3, which restores
the level lost to the zeros that upsampling inserts.

{c:func}`fd_resample_q15` turns 64 inputs into 96 outputs, and the constant
10000 comes out at 10000. The block length need not be a multiple of 2 or
3, and the function returns the number of outputs it wrote.

`fd_resample.h` also has half-band filters for factors of 2, and CIC
decimators for large factors.

## See also

The reference pages for [`fd_corr.h`](../api/dsp/fd_corr.md),
[`fd_lms.h`](../api/dsp/fd_lms.md) and
[`fd_resample.h`](../api/dsp/fd_resample.md) cover convolution, the
Levinson-Durbin recursion and the other LMS variants. Cycle counts are on the
[flexdsp performance page](../perf/dsp.md).
