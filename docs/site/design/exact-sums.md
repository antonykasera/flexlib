# Exact sums

Suppose a 32-tap q15 FIR filter adds 32 products. Each product is a Q30
integer of up to $2^30$, and their sum can need 36 bits. A library has to
decide what happens to the bits that do not fit in 32.

flexlib keeps the whole sum in an integer accumulator wide enough for all its
partial sums, and rounds once at the end. The result is then within 0.5 LSB
of the true value. Dot products, FIR filters, biquads, convolution,
correlation and matrix products all work this way.

## Three ways to handle a sum

| Method | Effect |
|---|---|
| Shift each product down before adding it | The sum fits, but each shift drops low bits, and the error grows with the number of terms |
| Let the sum wrap | A large result loses its high bits and changes sign |
| Keep a wide accumulator | The final rounding is the one error |

flexlib keeps a wide accumulator. It picks the narrowest width that is safe
for the coefficients, which keeps the cost down.

## How wide is wide enough

For inputs below 1, a partial sum of $h_i x_i$ in q15 stays below
$2^30 sum |h|$. The width follows from $sum |h|$, the sum of the
coefficients' magnitudes:

| Format | Product | $sum \|h\| < 2$ | $sum \|h\| >= 2$ |
|---|---|---|---|
| q15 | Q30, 32 bits | 32-bit accumulator | 64-bit accumulator |
| q31 | Q62, 64 bits | 64-bit accumulator | 96-bit accumulator |

A lowpass with a gain of 1 has $sum |h|$ a little above 1, which puts it in
the narrow column. Filters with more gain use the wider accumulator, which takes
more cycles.

The bound depends on the coefficients alone, and init works it out once.
{c:func}`fd_fir_init_q15` and {c:func}`fd_fir_init_q31` compute $sum |h|$
with {c:func}`fd_fir_gain_q15` or {c:func}`fd_fir_gain_q31`, then pick the
kernel. An interpolator picks one per branch.

{c:func}`fd_conv_q15` and {c:func}`fd_corr_q15` have no init. They test
$max |a| sum |b|$ and $max |b| sum |a|$ on each call. A filter with
$sum |h| < 2$, or 12-bit data, keeps the sums at 32 bits in q15 and 64 bits
in q31.

The kernel changes the cycle count. The result stays the same.

## Biquad sections

A biquad section sums five products, $b0 x + b1 x1 + b2 x2 + a1 y1 + a2 y2$.
When $|b0| + |b1| + |b2| + |a1| + |a2| < 4$, the sum fits 64 bits in q31, or
32 bits in q15, and runs in one accumulator.

Shelves and peaks often pass 4. Their b and a parts are then summed apart,
each exact in 64 bits in q31 and 32 bits in q15, and added with an overflow
check.

Sections whose stored b or a part alone reaches 4 use 96-bit sums in q31 and
64-bit sums in q15. Init picks the kernel for each section.

## Matrix and vector products

The functions of [`fm_linalg.h`](../api/math/fm_linalg.md) sum three or four
products per output.

In q31, each product is a 64-bit integer, and four of them can add up past
the int64 range. A separate sum of the products' high words detects that
case. A sum outside the int64 range is at least 2 in magnitude, outside q31,
and the result saturates.

In float, each mantissa becomes an integer. The products are aligned to the
largest exponent and added in 64 bits. The error is at most
$0.5 ULP + 2^-32 sum |a_i b_i|$, where the second term comes from the
alignment shifts.

A loop in float arithmetic rounds after each operation instead, and its error
grows with the number of terms. When terms cancel, as in $10^8 + 1 - 10^8$,
that loop returns 0.

## Rounding

Results round to nearest. A value halfway between two outputs, a tie, rounds
up, toward $+inf$. For a Q30 sum s and a q15 output:

```c
y = (s + (1 << 14)) >> 15;   /* arithmetic shift */
```

Truncating, without the added half LSB, saves one instruction. Its error
lies in $(-1, 0]$ LSB, with a mean of $-0.5$ LSB. That mean is a constant
offset in the output, and a stage that integrates or averages adds it up.

| Function | Rounding | Mean error over $10^6$ outputs, LSB |
|---|---|--:|
| {c:func}`fd_fir_q15` | to nearest | {acc}`FIR q15, 32 taps; flexdsp @ bias` |
| `arm_fir_q15` | truncates | {acc}`FIR q15, 32 taps; CMSIS-DSP @ bias` |

The FFT stages round ties down instead.
[Block floating point](block-floating-point.md) explains why.

## Saturation

After rounding, the result is clamped to the output range,
$[-2^15, 2^15 - 1]$ for q15 and $[-2^31, 2^31 - 1]$ for q31. A filter driven
past full scale then clips, instead of jumping to the opposite sign.

## CMSIS-DSP

The corresponding CMSIS-DSP functions, as built for the Cortex-M3:

| Function | Accumulation | Result |
|---|---|---|
| `arm_fir_q15` | 64 bits | truncated and saturated |
| `arm_fir_q31` | 64 bits | truncated, and wraps outside q31 |
| `arm_dot_prod_q31` | each product shifted right by 14 bits, then summed | the error grows with the number of terms |
| `arm_mat_mult_q31` | 64 bits, partial sums not saturated | its documentation asks for inputs scaled down by $log2(n)$ bits |

Cycle counts and measured errors are on the
[flexdsp](../perf/dsp.md) and [flexmath](../perf/math.md) performance pages.
