/**
 * @file pid.hpp
 * @brief PID controller, over fm_pid.h
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_MATH_PID_HPP
#define FLEXLIB_MATH_PID_HPP

#include "flexlib/detail/block.hpp"
#include "fm_pid.h"

namespace flexlib::math {

/** PID controller over `fm_pid_*`, in fm_q16 (Q16.16) or float, with the
 * gains, limits and anti-windup of fm_pid.h. */
template <typename T> class Pid {
  static_assert(std::is_same_v<T, fm_q16> || std::is_same_v<T, float>,
                "Pid takes fm_q16 or float");
  static constexpr bool q16 = std::is_same_v<T, fm_q16>;

public:
  /** The C state, `FM_PidQ16` or `FM_PidF32`. */
  using C = std::conditional_t<q16, FM_PidQ16, FM_PidF32>;

  /** A controller that init() sets up. */
  constexpr Pid() noexcept = default;
  /** A controller with per-step gains and output limits, $out_min <=
   * out_max$, and zero state. */
  Pid(T kp, T ki, T kd, T out_min, T out_max) noexcept {
    init(kp, ki, kd, out_min, out_max);
  }

  /** Set the gains and limits, and zero the state. */
  void init(T kp, T ki, T kd, T out_min, T out_max) noexcept {
    if constexpr (q16) {
      fm_pid_init_q16(&p_, kp, ki, kd, out_min, out_max);
    } else {
      fm_pid_init_f32(&p_, kp, ki, kd, out_min, out_max);
    }
  }
  /** Clear the integrator and take pv as the last measurement. */
  void reset(T pv) noexcept {
    if constexpr (q16) {
      fm_pid_reset_q16(&p_, pv);
    } else {
      fm_pid_reset_f32(&p_, pv);
    }
  }
  /** One step towards setpoint sp from measurement pv; returns the output. */
  T step(T sp, T pv) noexcept {
    if constexpr (q16) {
      return fm_pid_q16(&p_, sp, pv);
    } else {
      return fm_pid_f32(&p_, sp, pv);
    }
  }

  /** The C state, for the `fm_pid_*` functions. */
  C &c() noexcept { return p_; }
  /** The C state, for the `fm_pid_*` functions. */
  const C &c() const noexcept { return p_; }

private:
  C p_{};
};

} // namespace flexlib::math

#endif // FLEXLIB_MATH_PID_HPP
