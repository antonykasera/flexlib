# Math functions

Measuring an AC current on a Cortex-M3 sounds simple until the maths shows
up. The RMS value needs a square root and the phase an arctangent. Holding an
output voltage takes a PI controller.

flexmath does all of these in integer arithmetic, in Q15, Q31 and Q16.16. It
also has float versions of the common functions for code that works in
`float`.

## Square roots

This example computes the RMS value of a q15 signal:

```{literalinclude} ../examples/fm_sqrt.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_sqrt.out
:language: text
```

`rms_q15()` adds the squares in 64 bits, divides by n and takes the root with
one call to {c:func}`fm_isqrt64`. Four samples at 0.5 and -0.5 have a mean
square of 0.25, and its root comes back as 16384, which is 0.5 in Q15.

{c:func}`fm_rsqrt_q16` gives $1 / sqrt(4) = 0.5$ as 32768 in Q16.16. The
square root of a negative input is 0.

## Division

This example divides in Q15 and Q16.16, then divides by zero:

```{literalinclude} ../examples/fm_div.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_div.out
:language: text
```

1200 out of 4800 is 0.25, which is 8192 in Q15. 10 / 3 is 3.33333..., and
{c:func}`fm_div_q16` returns the nearest Q16.16 value, 218453.

Dividing by 0 does not trap. The result saturates toward the sign of the
dividend, and -100 / 0 gives -32768, the most negative Q15 value.

## Angles

flexmath measures angles in binary units. A full turn is $2^16$ in the Q15
functions and $2^32$ in the Q31 ones. A phase held in an unsigned integer
then wraps at a full turn on its own, with no modulo.

This example runs an oscillator at 1 kHz for a 48 kHz sample rate and
records the largest error of the sine and cosine:

```{literalinclude} ../examples/fm_trig.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_trig.out
:language: text
```

The phase step is $2^32 * 1000 / 48000$, rounded down to 89478485. Over ten
periods, {c:func}`fm_sincos_q31` stays within 1.000 LSB of the reference.
The bound in `fm_trig.h` is 1.11 LSB.

A quarter turn has a sine of 1, which is one step above the largest Q15
value. {c:func}`fm_sin_q15` returns 32767.

The inverse functions return angles in the same units:

```{literalinclude} ../examples/fm_atan.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_atan.out
:language: text
```

The I/Q sample (0.5, -0.5) has a phase of -8192, an eighth of a turn below
zero, which is -45 degrees. An accelerometer axis reading 0.5 g gives a tilt
of 5461, a twelfth of a turn or 30 degrees.

{c:func}`fm_atan2_q15` returns 0 for the origin, where the angle is
undefined.

## Float without an FPU

The float functions of flexmath take and return `float`, with integer
instructions doing the work inside. Infinities, NaN and subnormals follow the
C standard.

```{literalinclude} ../examples/fm_float.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_float.out
:language: text
```

{c:func}`fm_sqrtf` and {c:func}`fm_atan2f` give the polar form of (3, 4).
The length is 5, and the angle matches `atan2` from the C library to the
seventh decimal.

{c:func}`fm_sinf` reduces the argument $10^6$ to a full turn without losing
precision. Its result matches the `double` reference to seven decimals.

On a core with an FPU, {c:func}`fm_sqrtf` and {c:func}`fm_recipf` use its
square-root and divide instructions, with the same results. The other float
functions keep their integer code.

## Vectors, matrices and quaternions

This example rotates a vector by a q31 matrix and adds three float products:

```{literalinclude} ../examples/fm_linalg.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_linalg.out
:language: text
```

`INT32_MAX` stands for 1 in the rotation matrix. A quarter turn about z moves
0.5 along x to 0.5 along y, which is $2^30$ in q31.

{c:func}`fm_dot3_f32` keeps the sum $10^8 + 1 - 10^8$ exact and rounds it
once, which gives 1. The same sum in plain float arithmetic gives 0, because
$10^8 + 1$ rounds to $10^8$ in a float.

Orientation from a gyroscope uses quaternions. This example turns a body at
90 degrees per second about z for one second:

```{literalinclude} ../examples/fm_quat.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_quat.out
:language: text
```

{c:func}`fm_quat_integrate` advances the orientation by one 1 ms step per
call. After 1000 steps, {c:func}`fm_quat_rotate` maps the body's x axis to
(-0.000002, 1, 0), a quarter turn.

## PID control

This example holds an RC stage at 1.65 V with a PI controller in Q16.16. A
3.3 V PWM drives the stage, and its time constant is 100 steps:

```{literalinclude} ../examples/fm_pid.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fm_pid.out
:language: text
```

The gains are per step. `kp` is 1.5, and `ki` is 983, about 0.015 in Q16.16.
The output is clamped to the range 0 to 1, the PWM duty.

The voltage settles at 1.6500 V, and its peak is the same value. While the
output sits at a limit, the integrator stops, which keeps it from winding up.

### Small integral gains

A fast loop makes `ki` small. With Ki = 1 at 10 kHz, `ki` is 0.0001, or 6.55
steps of Q16.16. It rounds to 7, and the integrator runs 6.8% too fast.

Multiply the gains and both output limits by 1024 to keep those digits.
`ki` then rounds from 6710.9 to 6711. Shift the output right by 10 bits to get
back to the original scale. The scaled limits still have to fit in Q16.16,
which leaves room for outputs up to 31. {c:func}`fm_pid_f32` takes the small
gain unscaled and uses more cycles.

## See also

| Page | Contents |
|---|---|
| [`fm_sqrt.h`](../api/math/fm_sqrt.md) | roots and reciprocals |
| [`fm_div.h`](../api/math/fm_div.md) | division |
| [`fm_trig.h`](../api/math/fm_trig.md) | sine and cosine |
| [`fm_atan.h`](../api/math/fm_atan.md) | arctangent, arcsine and arccosine |
| [`fm_exp.h`](../api/math/fm_exp.md) | logarithms, exponentials and powers |
| [`fm_float.h`](../api/math/fm_float.md) | float functions on integer instructions |
| [`fm_linalg.h`](../api/math/fm_linalg.md) | vectors and matrices |
| [`fm_quat.h`](../api/math/fm_quat.md) | quaternions |
| [`fm_pid.h`](../api/math/fm_pid.md) | PID controllers |
| [Accuracy and rounding](accuracy.md) | an example with logarithms and exponentials |
| [flexmath performance](../perf/math.md) | cycle counts and measured errors |
