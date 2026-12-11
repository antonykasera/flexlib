# Spectral analysis

A vibration sensor on a motor delivers samples, and the interesting part is
which frequencies they hold. A window and an FFT give the whole spectrum.
When the question is whether one known frequency is present, a Goertzel
detector answers it for less.

## Windows

A block cut out of a longer signal has ragged edges, and the FFT hears them
as energy in the neighbouring bins. A window tapers the block to zero at
both ends. This example generates a periodic Hann window of 256 points and
measures its gains:

```{literalinclude} ../examples/fd_window.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_window.out
:language: text
```

The window starts at 0 and peaks at 32767 in the middle. The periodic form,
selected by `true`, is the one for spectra. The symmetric form suits filter
design.

The coherent gain, $sum w / n$, is 0.5. A tone's peak in the spectrum reads
low by that factor, -6.02 dB. The power gain, $sum w^2 / n$, is 0.375, and
broadband noise reads low by that factor.

## An FFT spectrum

This example takes the spectrum of a full-scale sine in bin 32 of a
512-point block, and finds its peak:

```{literalinclude} ../examples/fd_fft.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_fft.out
:language: text
```

{c:func}`fd_rfft_q15` transforms the 512 windowed samples in place, into 256
complex bins. It returns an exponent `e`, and bin k holds $X[k] 2^e$ in
integer units. The transform scales each stage by the headroom its data
needs, which keeps quiet inputs from losing precision.

{c:func}`fd_fft_db_q15` folds the exponent into the result and writes
$10 log10 |X|^2$ in Q16.16, with 0 dB at full scale.

The sine peaks in bin 32 at 42.14 dB. A full-scale sine has $|X| = n / 2 = 256$
in its bin, which is 48.16 dB. The window's coherent gain takes 6.02 dB off.

The first output, `db[0]`, mixes the DC term with the bin at $n / 2$. They
share a slot in the packed layout, and the search starts at bin 1.

[Block floating point](../design/block-floating-point.md) explains the
scaling and the exponent.

## Detecting one tone

A DTMF keypad tone is the sum of a row frequency and a column frequency. Key
5 combines 770 Hz and 1336 Hz. This example generates that tone and runs two
Goertzel detectors on 205 samples at 8 kHz:

```{literalinclude} ../examples/fd_tone.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_tone.out
:language: text
```

{c:func}`fd_nco_q15` generates each frequency from a phase step, at a
quarter of full scale. The detector at 770 Hz sees 25.2 dB more power than
the one at 852 Hz, the next row frequency up.

A Goertzel detector computes one DFT term at a chosen frequency, a sample at
a time, and keeps no buffer of past samples.

## See also

| Page | Contents |
|---|---|
| [`fd_window.h`](../api/dsp/fd_window.md) | fixed and parametric windows, and their gains |
| [`fd_fft.h`](../api/dsp/fd_fft.md) | transform sizes, rescaling and levels in dB |
| [`fd_tone.h`](../api/dsp/fd_tone.md) | the Goertzel detector, the NCO and the recursive oscillator |
| [flexdsp performance](../perf/dsp.md) | cycle counts and signal-to-noise ratios |
