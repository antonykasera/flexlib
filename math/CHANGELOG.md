# flexmath changelog

## 1.0.0-rc.1 (2026-12-22)

- 1.0.0 keeps the flexmath API listed in `api/flexlib.api` ([README](../README.md#versioning)). It has 89 functions, the fixed-point types and the C++ `PidQ16` and `PidF32` classes.
- `fm_core.h` and `fm_sum.h` are not part of the API. flexlib 0.19.0 moved them to `internal/`.

## 0.2.7 (2026-12-08)

- The headers declare C linkage when compiled as C++.

## 0.2.6 (2026-12-05)

- `fm_sqrtf` and `fm_recipf` use VSQRT and VDIV on cores with an FPU, with the same results. On a Cortex-M33 `fm_sqrtf` takes 73% fewer cycles.

## 0.2.5 (2026-11-21)

- `fm_add_q31` / `fm_sub_q31` take and return `fm_q31`, like the Q15 and Q16.16 forms (was `int32_t`, the same type: no change for callers).

## 0.2.4 (2026-11-12)

- Licensed under Apache-2.0 (was MIT; earlier releases are granted under Apache-2.0 too). No code change.

## 0.2.3 (2026-11-11)

- `fm_core.h`: the sine table and the unrounded log2 core, shared with flexdsp. Internal; no API change, no change in results.

## 0.2.2 (2026-11-11)

- `fm_sum.h`: the exact sum-of-products helpers, shared with flexdsp. Internal; no API change, no change in results.

## 0.2.1 (2026-11-10)

- Public headers moved to `math/include/`. No API change.
- `fm_pid`: anti-windup now stops the integrator at the output limit while the output is saturated; a saturating step no longer overshoots (it could by ~7%). 171 / 501 cycles (was 147 / 442).

## 0.2.0 (2026-11-09)

- `fm_float`: sqrtf, recipf, rsqrtf, sinf / cosf / sincosf, atan2f / asinf / acosf, log2f / logf / exp2f / expf.
- `fm_linalg`: dot, cross, 3x3 / 4x4 matrix products in q31 and float.
- `fm_quat`: product, normalise, rotate, gyro integration.
- `fm_pid`: Q16.16 and float PID.
- No change to the 0.1.0 API.

## 0.1.0 (2026-11-09)

First release: `fm_fixed`, `fm_sqrt`, `fm_div`, `fm_trig`, `fm_atan`, `fm_exp`.
