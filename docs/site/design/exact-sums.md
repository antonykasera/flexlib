# Exact sums

A 32-tap q15 FIR filter adds 32 products. Each one is a Q30 integer of up to
$2^30$, and together they can need 36 bits. A 32-bit register is four bits
short, and something has to give.

flexlib keeps the whole sum, in an accumulator wide enough for it, and
rounds once at the end. The result is within 0.5 LSB of the true value.
Dot products, FIR filters, biquads, convolution, correlation and matrix
products all work this way.

## Three ways to handle a sum

| Method | Effect |
|---|---|
| Shift each product down before adding it | The sum fits, but each shift drops low bits, and the error grows with the number of terms |
| Let the sum wrap | A large result loses its high bits and changes sign |
| Keep a wide accumulator | The final rounding is the one error |

The first two save cycles and lose accuracy, each in its own way. flexlib
takes the third, in the narrowest width that is safe for your coefficients.

## How wide is wide enough

For inputs below 1, a partial sum of $h_i x_i$ in q15 stays below
$2^30 sum |h|$. That puts the whole decision in one number, $sum |h|$, the
sum of the coefficients' magnitudes.

| Format | Product | $sum \|h\| < 2$ | $sum \|h\| >= 2$ |
|---|---|---|---|
| q15 | Q30, 32 bits | 32-bit accumulator | 64-bit accumulator |
| q31 | Q62, 64 bits | 64-bit accumulator | 96-bit accumulator |

A lowpass with a gain of 1 has $sum |h|$ a little above 1 and lands in the
narrow column. Give the filter more gain and it moves to the wide one, which
takes more cycles.

The bound depends on the coefficients alone, which lets init settle it once.
{c:func}`fd_fir_init_q15` and {c:func}`fd_fir_init_q31` compute $sum |h|$
with {c:func}`fd_fir_gain_q15` or {c:func}`fd_fir_gain_q31`, then pick the
kernel. An interpolator picks one per branch.

{c:func}`fd_conv_q15` and {c:func}`fd_corr_q15` have no init. They check
$max |a| sum |b|$ and $max |b| sum |a|$ on each call instead. When one input
is a filter with $sum |h| < 2$, or the data is 12-bit, the sums stay at
32 bits in q15 and 64 bits in q31.

Either way, the kernel moves the cycle count and leaves the result alone.

## Biquad sections

A biquad section sums five products, $b0 x + b1 x1 + b2 x2 + a1 y1 + a2 y2$.
When the five coefficients' magnitudes add up to less than 4, the sum fits
64 bits in q31, or 32 bits in q15, and one accumulator holds it.

Shelves and peaks like to pass 4. Their b and a parts are then summed
separately, each exact in 64 bits in q31 and 32 bits in q15. An overflow
check guards the add that joins them.

If the stored b or a part alone reaches 4, the section moves up to 96-bit
sums in q31 and 64-bit sums in q15. Init picks the kernel section by section,
and one cascade can mix all three.

## Matrix and vector products

The functions of [`fm_linalg.h`](../api/math/fm_linalg.md) sum three or four
products per output. The sums are short, but q31 and float each hide a trap.

In q31, each product is a 64-bit integer, and four of them can add up past
the int64 range. A separate sum of the products' high words spots that case.
Such a sum is at least 2 in magnitude, outside q31, and the result
saturates.

In float, each mantissa becomes an integer. The products are aligned to the
largest exponent and added in 64 bits. The error is at most
$0.5 ULP + 2^-32 sum |a_i b_i|$, where the second term comes from the
alignment shifts.

A plain float loop rounds after each operation, and its error grows with the
number of terms. Give it $10^8 + 1 - 10^8$ and it returns 0. The 1 was there,
and the loop rounded it away.

## Rounding

Results round to nearest. A value halfway between two outputs, a tie, rounds
up, toward $+inf$. For a Q30 sum s and a q15 output:

```c
y = (s + (1 << 14)) >> 15;   /* arithmetic shift */
```

Truncating instead saves one instruction. Its error lies in $(-1, 0]$ LSB,
with a mean of $-0.5$ LSB. A single output hardly notices. A stage that
integrates or averages adds that half LSB up, sample after sample.

| Function | Rounding | Mean error over $10^6$ outputs, LSB |
|---|---|--:|
| {c:func}`fd_fir_q15` | to nearest | {acc}`FIR q15, 32 taps; flexdsp @ bias` |
| `arm_fir_q15` | truncates | {acc}`FIR q15, 32 taps; CMSIS-DSP @ bias` |

The FFT stages are the exception and round ties down.
[Block floating point](block-floating-point.md) explains why.

## Saturation

After rounding, the result is clamped to the output range,
$[-2^15, 2^15 - 1]$ for q15 and $[-2^31, 2^31 - 1]$ for q31. A filter driven
past full scale then clips at the rail, instead of jumping to the opposite
sign.

## CMSIS-DSP

For comparison, here is how CMSIS-DSP, built for the Cortex-M3, handles the
same sums.

| Function | Accumulation | Result |
|---|---|---|
| `arm_fir_q15` | 64 bits | truncated and saturated |
| `arm_fir_q31` | 64 bits | truncated, and wraps outside q31 |
| `arm_dot_prod_q31` | each product shifted right by 14 bits, then summed | the error grows with the number of terms |
| `arm_mat_mult_q31` | 64 bits, partial sums not saturated | its documentation asks for inputs scaled down by $log2(n)$ bits |
