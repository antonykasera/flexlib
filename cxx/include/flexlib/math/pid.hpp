/**
 * @file pid.hpp
 * @brief PID controllers in Q16.16 and float, over fm_pid.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_MATH_PID_HPP
#define FLEXLIB_MATH_PID_HPP

#include "fm_pid.h"

namespace flexlib::math {

/** PID controller over `fm_pid_*_q16`, in Q16.16, with the gains, limits and
 * anti-windup of fm_pid.h. */
class PidQ16 {
public:
  /** The C state. */
  using C = FM_PidQ16;

  /** A controller that init() sets up. */
  constexpr PidQ16() noexcept = default;
  /** A controller with per-step gains and output limits, $out_min <=
   * out_max$, and zero state. */
  PidQ16(fm_q16 kp, fm_q16 ki, fm_q16 kd, fm_q16 out_min,
         fm_q16 out_max) noexcept {
    init(kp, ki, kd, out_min, out_max);
  }

  /** Set the gains and limits, and zero the state. */
  void init(fm_q16 kp, fm_q16 ki, fm_q16 kd, fm_q16 out_min,
            fm_q16 out_max) noexcept {
    fm_pid_init_q16(&p_, kp, ki, kd, out_min, out_max);
  }
  /** Clear the integrator and take pv as the last measurement. */
  void reset(fm_q16 pv) noexcept { fm_pid_reset_q16(&p_, pv); }
  /** One step towards setpoint sp from measurement pv; returns the output. */
  fm_q16 step(fm_q16 sp, fm_q16 pv) noexcept { return fm_pid_q16(&p_, sp, pv); }

  /** The C state, for the `fm_pid_*_q16` functions. */
  C &c() noexcept { return p_; }
  /** The C state, for the `fm_pid_*_q16` functions. */
  const C &c() const noexcept { return p_; }

private:
  C p_{};
};

/** PID controller over `fm_pid_*_f32`, in float, with the gains, limits and
 * anti-windup of fm_pid.h. */
class PidF32 {
public:
  /** The C state. */
  using C = FM_PidF32;

  /** A controller that init() sets up. */
  constexpr PidF32() noexcept = default;
  /** A controller with per-step gains and output limits, $out_min <=
   * out_max$, and zero state. */
  PidF32(float kp, float ki, float kd, float out_min, float out_max) noexcept {
    init(kp, ki, kd, out_min, out_max);
  }

  /** Set the gains and limits, and zero the state. */
  void init(float kp, float ki, float kd, float out_min,
            float out_max) noexcept {
    fm_pid_init_f32(&p_, kp, ki, kd, out_min, out_max);
  }
  /** Clear the integrator and take pv as the last measurement. */
  void reset(float pv) noexcept { fm_pid_reset_f32(&p_, pv); }
  /** One step towards setpoint sp from measurement pv; returns the output. */
  float step(float sp, float pv) noexcept { return fm_pid_f32(&p_, sp, pv); }

  /** The C state, for the `fm_pid_*_f32` functions. */
  C &c() noexcept { return p_; }
  /** The C state, for the `fm_pid_*_f32` functions. */
  const C &c() const noexcept { return p_; }

private:
  C p_{};
};

} // namespace flexlib::math

#endif // FLEXLIB_MATH_PID_HPP
