# Accuracy and rounding

Suppose a filter needs $e^-1$ in Q16.16. The true value is 24109.347 steps of
$2^-16$. A result of 24109 is the nearest value the format holds, and 24110
is one step further off.

The headers bound the distance between each result and the true value. The
bounds come in two units, LSB and ULP, and the tests enforce them.

## Errors in LSB

This example computes three values in Q16.16 and compares each one with a
`double` reference:

```{literalinclude} ../examples/fm_exp.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_exp.out
:language: text
```

`err()` measures the distance in LSB, the step of the output format. For
Q16.16 that step is $2^-16$.

The first input is not quite 0.1. `FM_Q16_ONE / 10` truncates to 6553, which
is 0.0999908..., and its level is -20.000795 dB. The program prints it as
-20.0008.

The three results are 0.12, 0.35 and 0.10 LSB from their references. Their
bounds in `fm_exp.h` are 0.501, 0.54 and 0.65 LSB, and the program returns 0
when all three hold.

A bound of 0.5 LSB means the result is the nearest value the format holds.
The fixed-point square roots and quotients round to nearest, which puts them
at that bound.

## Errors in ULP

Float results are measured in ULP. One ULP is the gap between a float and the
next one of the same sign, which grows with the magnitude of the value.

{c:func}`fm_sqrtf`, {c:func}`fm_recipf` and {c:func}`fm_rsqrtf` are correctly
rounded. {c:func}`fm_sinf` and {c:func}`fm_cosf` stay within 0.515 ULP of the
true value.

## Rounded once

Many flexlib functions compute an exact intermediate result and round it a
single time. A dot product built with {c:func}`fm_mac_q31` keeps all its
products exact, and the final conversion rounds once.

That leaves one rounding error of at most 0.5 LSB per output, however many
terms the sum has. The FIR filters, biquads and correlations work the same
way. [Exact sums](../design/exact-sums.md) describes how.

## Ties

A value halfway between two steps is a tie, and functions break ties in
different ways. The fixed-point multiplies round ties toward +inf.
Conversions from float round them to even, and the FFT stages round them
down.

The header of each function states its rule.

## How the bounds are checked

A test fails when a result passes its bound. Functions of one 16-bit
argument are checked on all 65536 inputs. `make exhaustive` runs most scalar
functions over all $2^32$ inputs, or all pairs of 16-bit arguments.

The other functions run on $10^6$ to $10^7$ seeded inputs, plus their edge
cases. [Measurement](../design/measurement.md) gives the details. The
measured maxima are in the accuracy tables of the
[flexmath](../perf/math.md) and [flexdsp](../perf/dsp.md) performance pages.
