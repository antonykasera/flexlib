# flexmath

Cycle counts for flexmath and its baselines, one table per header, then the
errors. The board, build and method are on the [overview](index.md).

## Fixed point

[`fm_fixed.h`](../api/math/fm_fixed.md)

:::{bench-rows} fm_fixed.h
(float)q * 2^-15
(float)q * 2^-31
(q15)(x * 32768.0f)
(q31)(x * 2^31)
:::

## Square roots

[`fm_sqrt.h`](../api/math/fm_sqrt.md)

:::{bench-rows} fm_sqrt.h
arm_sqrt_
(uint32_t)sqrtf
sqrtf on Q16.16
1/sqrtf on Q16.16
:::

## Division

[`fm_div.h`](../api/math/fm_div.md)

:::{bench-rows} fm_div.h
arm_divide_
(int64_t)a * 65536 / b
2^32 / (int64_t)x
a / b in float
1 / x in float
:::

## Sine and cosine

[`fm_trig.h`](../api/math/fm_trig.md)

:::{bench-rows} fm_trig.h
arm_sin_q
:::

## Inverse trigonometry

[`fm_atan.h`](../api/math/fm_atan.md)

:::{bench-rows} fm_atan.h
arm_atan2_q
:::

## Logarithms and exponentials

[`fm_exp.h`](../api/math/fm_exp.md)

:::{bench-rows} fm_exp.h
arm_vlog_
exp2f via float
expf via float
log2f via float
logf via float
powf via float
:::

## Float functions

[`fm_float.h`](../api/math/fm_float.md)

:::{bench-rows} fm_float.h
sqrtf$
sqrtf, same inputs
1.0f / x
1.0f / sqrtf(x)
sinf$
cosf$
arm_sin_f32
arm_cos_f32
atan2f$
arm_atan2_f32
asinf$
acosf$
sinf, |x|
log2f, same
logf, same
exp2f, same
expf, same
:::

## Vectors and matrices

[`fm_linalg.h`](../api/math/fm_linalg.md)

:::{bench-rows} fm_linalg.h
arm_mat_mult_
dot3, float
cross3, float
mat3 mul, float
mat4 mul, float
:::

## Quaternions

[`fm_quat.h`](../api/math/fm_quat.md)

:::{bench-rows} fm_quat.h
arm_quaternion_
quat mul, float
quat rotate, float
quat normalize, 1 / sqrtf
quat integrate, float
:::

## PID

[`fm_pid.h`](../api/math/fm_pid.md)

:::{bench-rows} fm_pid.h
arm_pid_
pid f32, the same in plain float
:::

## Accuracy

These errors come from host runs against a `double` or exact reference. They
are in LSB of each function's output format, or in ULP for float. Bias is the
mean signed error. CMSIS-DSP is built from the same sources as on the bench,
with its default flags.

:::{accuracy-rows} flexmath
:::
