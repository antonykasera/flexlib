# Block floating point

White noise 40 dB below full scale is a quiet input for a 256-point q15 FFT.
The values grow as they pass through the stages, and an FFT that scales each
stage down by a fixed amount sheds the low bits the quiet signal lives in.

The FFTs of [`fd_fft.h`](../api/dsp/fd_fft.md) use block floating point
instead. The values in a block share one exponent, and each stage is scaled
by the headroom its data needs. The transform returns the exponent it ended
with.

## The result and its exponent

Each transform works in place and returns an exponent e:

```c
int32_t e = fd_cfft_q15(x, 256);
/* bin k is (x[k].re + i x[k].im) * 2^e, in units of the input's LSB */
```

The result is the plain DFT sum, without the factor $1 / n$. The inverse
transforms include $1 / n$. A block of zeros gives zeros and $e = 0$.

A value v in the result stands for $v 2^e$. With $e = 3$, a bin holding 1000
means 8000 input LSBs. Two spectra compare directly when their exponents
match, and {c:func}`fd_fft_rescale_q15` makes them match.

## How each stage is scaled

Before each stage, a scan finds b, the number of bits the largest magnitude
in the block needs. A block whose largest value is 1000 needs 10 bits plus
the sign, which leaves 5 bits of headroom in q15.
{c:func}`fd_headroom_q15` returns that number.

Each kind of stage can grow its largest value by a known factor. The stage
shifts its input by enough to keep the output inside the integer type:

| Stage | Growth bound | q15 shift | q31 shift |
|---|---|---|---|
| radix-2 | 2 | $b - 14$ | $b - 30$ |
| radix-4, no twiddles | 4 | $b - 13$ | $b - 29$ |
| radix-4, twiddles | $(1 + 3 sqrt 2)(1 + 2^-15) < 2^2.4$ | $b - 12$ | $b - 28$ |

A positive shift is to the right, and a negative one to the left. A loud
block shifts right. A quiet block shifts left, and keeps low bits that a
fixed scale-down would drop. The exponent e is the sum of the shifts over
the stages.

The twiddle factors are the complex constants $exp(-2 pi i k / n)$ that a
stage multiplies some of its inputs by. The first radix-4 stage has none,
which is why it grows less.

The first scan runs with the bit reversal, and each later one reads the
block once. At 256 points, a q15 scan takes {cy}`fft q15 scan, 256` cycles,
and the first radix-4 stage {cy}`fft q15 stage q = 1, 256` cycles.

## Rounding ties down

Each stage output is the exact sum of its products, rounded once to nearest.
Ties round down, toward $-inf$. The rest of flexlib rounds ties up, as
[Exact sums](exact-sums.md) describes.

Rounding ties down keeps each stage inside its bound. Take the first radix-4
stage in q15 with the inputs 32767, -32768, 32767, -32768. One of its four
outputs is $x0 - x1 + x2 - x3 = 131070$, and the stage divides it by 4, which
gives 32767.5.

Rounded up, that tie would be 32768, which does not fit an `int16_t`. Rounded
down it is 32767. No stage output saturates or wraps.

The cost is a small negative bias that grows with the number of stages. Over
2000 blocks of white noise, the mean error of {c:func}`fd_cfft_q15` at DC is
{acc}`cfft q15; flexdsp; 256 @ dc, real part` LSB at 256 points and
{acc}`cfft q15; flexdsp; 1024 @ dc, real part` LSB at 1024 points. The
largest mean error at another bin is
{acc}`cfft q15; flexdsp; 1024 @ other bins, largest` LSB at 1024 points.

## CMSIS-DSP

`arm_cfft_q15` scales each stage by a fixed amount, and its output format is
fixed for each size, 9.7 at 256 points:

| Transform | Rounding | SNR at -40 dB, 256 points (dB) | Mean error at DC, 256 points (LSB) | Mean error at DC, 1024 points (LSB) |
|---|---|--:|--:|--:|
| {c:func}`fd_cfft_q15` | to nearest, ties down | {acc}`cfft q15; flexdsp; 256; white, -40 dB @ snr db` | {acc}`cfft q15; flexdsp; 256 @ dc, real part` | {acc}`cfft q15; flexdsp; 1024 @ dc, real part` |
| `arm_cfft_q15` | truncates | {acc}`cfft q15; CMSIS-DSP; 256; white, -40 dB @ snr db` | {acc}`cfft q15; CMSIS-DSP; 256 @ dc, real part` | {acc}`cfft q15; CMSIS-DSP; 1024 @ dc, real part` |

The CMSIS-DSP errors are in LSB of its own output format. The cycle counts,
and the SNR at other sizes, are on the [flexdsp performance page](../perf/dsp.md).

## The float forms

The float FFTs run the q31 transforms on block floating point. The float
FIR filter and the float convolution and correlation do the same with their
q31 kernels.

{c:func}`fd_fir_f32` converts its coefficients once, at the smallest
exponent with $sum |h| < 2$, and runs the narrow q31 kernel. It holds the
inputs as q31 values at one exponent E.

E rises at once with a louder chunk, and falls after `ntaps - 1` inputs
without one. When E changes, the history is converted again from the float
copy, and each held input is rounded once. Each output is the exact 64-bit
sum, rounded once to float.

{c:func}`fd_conv_f32` and {c:func}`fd_corr_f32` hold the longer input at its
own exponent, with $|q| < 2^31$. They hold the shorter one at the smallest
exponent with $sum |q| < 2^32$. Each pair of indices meets in at most one
output, which keeps the partial sums below $2^63$ and the 64-bit kernels
exact.

## Using the exponent

{c:func}`fd_fft_rescale_q15` moves bins to another exponent, rounded and
saturated. Rescaling to $log2 n$ gives $X / n$, the scaling of CMSIS-DSP.

{c:func}`fd_fft_db_q15` returns $10 log10 |X|^2$ with e folded in. 0 dB is
full scale, whatever scaling the transform chose.

To compare two transforms, rescale the one with the smaller exponent to the
larger one.

{c:func}`fd_corr_fft_q15` returns an exponent the same way.
{c:func}`fd_autocorr_q15` returns one that puts $r[0]$ in $[2^30, 2^31)$.
