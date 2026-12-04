# Audio features

Suppose a keyword spotter listens to a microphone at 16 kHz. Its neural
network does not take raw samples. It takes a few numbers per 32 ms frame
that describe the shape of the spectrum, the mel-frequency cepstral
coefficients.

`fd_mfcc.h` computes them in integer arithmetic, with the FFT and window
from flexdsp. The mel bands are designed in integer arithmetic too, which
gives the same tables on all targets.

## One frame

This example takes a 512-sample frame of a 1 kHz tone and reduces it to 10
coefficients:

```{literalinclude} ../examples/fd_mfcc.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_mfcc.out
:language: text
```

The frame goes through a Hann window and a 512-point real FFT. The result is
256 bins with a block exponent `e`.

{c:func}`fd_mel_q15` adds the power of those bins into 40 triangular bands,
spaced evenly in mel between 20 Hz and 8 kHz. The sums are exact, in 64 bits,
with a shared exponent `r`.

The tone lands in band 13, the band centred on 986 Hz. Its neighbour, band
14, is centred on 1092 Hz.

{c:func}`fd_log_q16` takes the natural log of each band in Q16.16, within
0.51 LSB. {c:func}`fd_dct2_q31` then keeps the first 10 outputs of an
orthonormal DCT-II over the 40 logs, in the same Q16.16 format.

The first coefficient, 20.00 here, follows the overall level of the frame.
The others, such as 4.81 for `c[1]`, describe the shape of the spectrum
across the bands.

## Setting up the tables

{c:func}`fd_mel_init` designs the bands once, for a given FFT length, sample
rate and frequency range. It writes into two arrays you provide, `cnt` with
one entry per band plus one, and `wt` with one entry per bin.

{c:func}`fd_dct2_init` fills a table of `bands * k` coefficients for the DCT.
Both tables must outlive the objects that use them, and both functions
return `FD_ERR_RANGE` for a parameter out of range.

## See also

| Page | Contents |
|---|---|
| [`fd_mfcc.h`](../api/dsp/fd_mfcc.md) | parameter ranges of the mel bands, logs and DCT |
| [Spectral analysis](spectral.md) | the window and the FFT |
| [Neural networks](neural-networks.md) | the model that takes these features |
| [flexdsp performance](../perf/dsp.md#audio-features) | cycle counts for a full frame |
