# Fixed-point numbers

A 16-bit audio sample of 16384 is half of full scale. Read as Q15, the
integer stands for 16384 / 2^15 = 0.5, and arithmetic on it stays in integer
instructions. On the STM32F103, {c:func}`fm_mul_q15` multiplies two Q15
values in {cy}`fm_mul_q15 (inline)` cycles.

`fm_fixed.h` defines the three formats flexlib uses. It also has the
arithmetic on them and the conversions to and from float.

## The formats

| Type | Storage | Range | Step |
|---|---|---|---|
| `fm_q15` | `int16_t` | $[-1, 1)$ | $2^-15$ |
| `fm_q31` | `int32_t` | $[-1, 1)$ | $2^-31$ |
| `fm_q16` | `int32_t` | $[-32768, 32768)$ | $2^-16$ |

Q15 and Q31 hold fractions of full scale, such as samples and filter
coefficients. Q16.16 holds quantities with units, such as a 1.65 V setpoint
or a temperature of 23.6 °C. `FM_Q16_ONE` is 1.0 in Q16.16.

## Sums of products

A dot product adds many products. Rounding each one would add up their
errors. This example sums three products and rounds once:

```{literalinclude} ../examples/fm_fixed.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_fixed.out
:language: text
```

{c:func}`fm_mac_q31` adds each product to a 64-bit accumulator in Q62, with
no rounding. {c:func}`fm_q62_to_q31` rounds the sum to Q31 once, at the end.
The result is 0.75, the true dot product.

The accumulator does not saturate. Its running sum has to stay in $[-2, 2)$.
That holds when the |values| on one side add up to less than 2, as in a
filter whose |coefficients| sum to less than 2.

## Saturation

The second number in the output comes from `fm_mul_q15(INT16_MIN, INT16_MIN)`,
which is -1 times -1 in Q15. The true product, +1, lies one step above the
largest Q15 value.

{c:func}`fm_mul_q15` saturates and returns 32767. A plain multiply and shift
gives -32768 here, a full-scale answer with the wrong sign.

Add, subtract and multiply saturate in all three formats. To clamp a wider
intermediate result, use {c:func}`fm_sat_q15` or {c:func}`fm_sat_q31`.

## Rounding

Multiplies round to nearest, with ties toward +inf. Conversions from float
round to nearest with ties to even, and NaN converts to 0.

Conversions to float give the nearest float. For Q15 that is the value
itself, because a float carries 24 significant bits.

## See also

| Page | Contents |
|---|---|
| [`fm_fixed.h`](../api/math/fm_fixed.md) | saturation, arithmetic, accumulation and float conversions |
| [Accuracy and rounding](accuracy.md) | the error units |
| [flexmath performance](../perf/math.md) | cycle counts and measured errors |
