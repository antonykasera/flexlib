# flexmath

| Task | Function |
|---|---|
| Add or multiply with saturation | {c:func}`fm_add_q15`, {c:func}`fm_mul_q31` |
| Sum products with one rounding | {c:func}`fm_mac_q31`, {c:func}`fm_q62_to_q31` |
| Convert float to fixed point | {c:func}`fm_f32_to_q15`, {c:func}`fm_f32_to_q16` |
| Integer square root | {c:func}`fm_isqrt32`, {c:func}`fm_isqrt64` |
| Square root in Q15 or Q16.16 | {c:func}`fm_sqrt_q15`, {c:func}`fm_sqrt_q16` |
| Normalise by $1 / sqrt(x)$ | {c:func}`fm_rsqrt_q16` |
| Divide two values | {c:func}`fm_div_q15`, {c:func}`fm_div_q16` |
| Sine and cosine of a phase | {c:func}`fm_sincos_q15`, {c:func}`fm_sincos_q31` |
| Phase of an I/Q sample | {c:func}`fm_atan2_q15` |
| Tilt from an accelerometer axis | {c:func}`fm_asin_q15` |
| Level in dB | {c:func}`fm_db_q16` |
| Exponential decay | {c:func}`fm_exp_q16` |
| Power with a fractional exponent | {c:func}`fm_pow_q16` |
| Float math that needs no FPU | {c:func}`fm_sqrtf`, {c:func}`fm_sinf`, {c:func}`fm_atan2f`, {c:func}`fm_logf` |
| Rotate a 3-D vector by a matrix | {c:func}`fm_mat3_vec_q31`, {c:func}`fm_mat3_vec_f32` |
| Rotate a vector by a quaternion | {c:func}`fm_quat_rotate` |
| Integrate gyro rates | {c:func}`fm_quat_integrate` |
| Run a PID controller | {c:func}`fm_pid_q16`, {c:func}`fm_pid_f32` |
