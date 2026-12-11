# Correlation, adaptive filters and resampling

Two microphones hear the same sound a fraction of a millisecond apart, and
correlation measures the gap. Two related jobs share this page. An adaptive
filter learns an unknown system from its input and output, and a resampler
joins parts of a design that run at different rates.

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

The copy blends the burst delayed by 37 and by 38 samples, 3 parts to 1,
which puts it at 37.25. {c:func}`fd_corr_q15` computes each lag as an exact
sum, scaled by $2^-8$ and rounded once. The shift of 8 is $log2$ of 256, the
length of the shorter input, and keeps the sums from saturating.

{c:func}`fd_peak_q15` takes the largest lag and fits a parabola through it
and its two neighbours. The vertex lands at 37.11, 0.14 samples short of the
true delay. A parabola is a guess at the shape of the peak, and how close it
gets depends on that shape.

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

The system's taps are 0.3, -0.2, 0.1 and 0.05. After 4000 samples,
{c:func}`fd_lms_coefs_q15` reads back the same four values, with a largest
difference of 0 LSB.

`FD_LMS_NORM` divides each update by the input power $x'x$. The step size,
8192 or 0.25 in q15, then works the same for a whisper as for a shout. Both
forms keep their weights in Q30, in 32 bits, and each output is an exact sum,
rounded once.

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
the 3 polyphase branches, with its cutoff at 0.9 of the lower Nyquist
frequency, 14.4 kHz here. Its gain of 3 makes up for the zeros that
upsampling inserts.

{c:func}`fd_resample_q15` turns 64 inputs into 96 outputs, and 10000 comes
out as 10000. Blocks need not be a multiple of 2 or 3. The function returns
how many outputs it wrote.

## See also

| Page | Contents |
|---|---|
| [`fd_corr.h`](../api/dsp/fd_corr.md) | convolution, autocorrelation and the Levinson-Durbin recursion |
| [`fd_lms.h`](../api/dsp/fd_lms.md) | the plain, normalised and sign-error LMS forms |
| [`fd_resample.h`](../api/dsp/fd_resample.md) | half-band filters for factors of 2, and CIC decimators for large factors |
| [flexdsp performance](../perf/dsp.md) | cycle counts |
