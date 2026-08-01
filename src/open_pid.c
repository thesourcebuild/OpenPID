/**
 * @file open_pid.c
 * @brief Implementation of the OpenPID controller library.
 *
 * This translation unit implements a fixed-step PID controller with direct or
 * reverse action, derivative-on-measurement, proportional-on-measurement,
 * proportional setpoint weighting, clamped or back-calculation anti-windup,
 * optional derivative filtering, and optional output slew-rate limiting.
 *
 * @copyright Copyright (c) 2026 Muhammad Hassaan Shah. All rights reserved.
 */

/*=======================================================================================
 * Includes
 *=======================================================================================*/

#include "open_pid.h"

/*=======================================================================================
 * Private Defines
 *=======================================================================================*/

/* No private defines. */

/*=======================================================================================
 * Private Macros
 *=======================================================================================*/

/* No private macros. */

/*=======================================================================================
 * Private Types
 *=======================================================================================*/

/* No private types. */

/*=======================================================================================
 * External Data Variables
 *=======================================================================================*/

/* No external data variables. */

/*=======================================================================================
 * Private Variables
 *=======================================================================================*/

/* No private variables. */

/*=======================================================================================
 * Private Function Prototypes
 *=======================================================================================*/

static pid_float_t clampf(pid_float_t v, pid_float_t lo, pid_float_t hi);
static pid_float_t pid_calculate(PID_struct_t *pid, pid_float_t setpoint,
                           pid_float_t measurement);
static pid_float_t ms_to_seconds(uint32_t sample_time_ms);
static uint32_t seconds_to_ms(pid_float_t sample_time);

/*=======================================================================================
 * Public Functions
 *=======================================================================================*/

void pid_init(PID_struct_t *pid, const pid_float_t *setpoint, const pid_float_t *input,
              pid_float_t *output, pid_float_t Kp, pid_float_t Ki, pid_float_t Kd, pid_float_t sample_time,
              pid_float_t out_min, pid_float_t out_max) {
  if (pid != NULL) {
    pid->Kp = (Kp < 0.0f) ? 0.0f : Kp;
    pid->Ki = (Ki < 0.0f) ? 0.0f : Ki;
    pid->Kd = (Kd < 0.0f) ? 0.0f : Kd;

    pid->tau = 0.0f;
    pid->rate_limit = 0.0f;
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
    pid->Kaw = 0.0f;
#endif
    pid->direction = PID_DIRECT;
    pid->mode = PID_MODE_MANUAL;
    pid->p_on = PID_P_ON_ERROR;
    pid->setpoint_weight = 1.0f;
    pid->tick_source = NULL;
    pid->setpoint_ref = setpoint;
    pid->input_ref = input;
    pid->output_ref = output;
    pid->last_compute_ms = 0U;
    pid->compute_initialized = False;

    pid->sample_time = (sample_time > 0.0f) ? sample_time : 1.0f;

    if (out_min < out_max) {
      pid->out_min = out_min;
      pid->out_max = out_max;
    } else {
      pid->out_min = 0.0f;
      pid->out_max = 255.0f;
    }

    pid_reset(pid);
  }
}

void pid_init_ms(PID_struct_t *pid, const pid_float_t *setpoint, const pid_float_t *input,
                 pid_float_t *output, pid_float_t Kp, pid_float_t Ki, pid_float_t Kd,
                 uint32_t sample_time_ms, pid_float_t out_min, pid_float_t out_max) {
  pid_init(pid, setpoint, input, output, Kp, Ki, Kd,
           ms_to_seconds(sample_time_ms), out_min, out_max);
}

pid_float_t pid_update(PID_struct_t *pid) {
  pid_float_t output = 0.0f;

  if (pid != NULL) {
    output = pid->prev_output;

    if (pid->setpoint_ref != NULL && pid->input_ref != NULL) {
      output = pid_calculate(pid, *pid->setpoint_ref, *pid->input_ref);
      if (pid->output_ref != NULL) {
        *pid->output_ref = output;
      }
    }
  }

  return output;
}

bool pid_compute(PID_struct_t *pid) {
  bool computed = False;

  if (pid != NULL && pid->mode != PID_MODE_MANUAL && pid->tick_source != NULL &&
      pid->setpoint_ref != NULL && pid->input_ref != NULL) {
    uint32_t now = pid->tick_source();
    uint32_t sample_ms = seconds_to_ms(pid->sample_time);
    if (sample_ms == 0U) {
      sample_ms = 1U;
    }

    if (!pid->compute_initialized ||
        (uint32_t)(now - pid->last_compute_ms) >= sample_ms) {
      (void)pid_update(pid);
      pid->last_compute_ms = now;
      pid->compute_initialized = True;
      computed = True;
    }
  }

  return computed;
}

void pid_set_tunings(PID_struct_t *pid, pid_float_t Kp, pid_float_t Ki, pid_float_t Kd) {
  if (pid != NULL && Kp >= 0.0f && Ki >= 0.0f && Kd >= 0.0f) {
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
  }
}

void pid_set_derivative_filter(PID_struct_t *pid, pid_float_t tau) {
  if (pid != NULL && tau >= 0.0f) {
    pid->tau = tau;
  }
}

void pid_set_sample_time(PID_struct_t *pid, pid_float_t sample_time) {
  if (pid != NULL && sample_time > 0.0f) {
    pid->sample_time = sample_time;
  }
}

void pid_set_sample_time_ms(PID_struct_t *pid, uint32_t sample_time_ms) {
  pid_set_sample_time(pid, ms_to_seconds(sample_time_ms));
}

uint32_t pid_get_sample_time_ms(const PID_struct_t *pid) {
  uint32_t sample_time_ms = 0U;

  if (pid != NULL) {
    sample_time_ms = seconds_to_ms(pid->sample_time);
  }

  return sample_time_ms;
}

void pid_set_output_limits(PID_struct_t *pid, pid_float_t out_min, pid_float_t out_max) {
  if (pid != NULL && out_min < out_max) {
    pid->out_min = out_min;
    pid->out_max = out_max;

    pid->integrator = clampf(pid->integrator, out_min, out_max);
    pid->prev_output = clampf(pid->prev_output, out_min, out_max);
  }
}

#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
void pid_set_anti_windup_gain(PID_struct_t *pid, pid_float_t Kaw) {
  if (pid != NULL && Kaw >= 0.0f) {
    pid->Kaw = Kaw;
  }
}
#endif

void pid_set_rate_limit(PID_struct_t *pid, pid_float_t rate_limit) {
  if (pid != NULL) {
    pid->rate_limit = (rate_limit > 0.0f) ? rate_limit : 0.0f;
  }
}

void pid_set_direction(PID_struct_t *pid, PID_Direction_Enum_t direction) {
  if (pid != NULL) {
    pid->direction = direction;
  }
}

void pid_set_proportional_mode(PID_struct_t *pid, PID_POn_Enum_t p_on) {
  if (pid != NULL) {
    if (p_on == PID_P_ON_ERROR) {
      pid->p_on = PID_P_ON_ERROR;
      pid->setpoint_weight = 1.0f;
    } else if (p_on == PID_P_ON_MEASUREMENT) {
      pid->p_on = PID_P_ON_MEASUREMENT;
      pid->setpoint_weight = 0.0f;
    } else if (p_on == PID_P_ON_WEIGHTED) {
      pid->p_on = PID_P_ON_WEIGHTED;
      if (pid->setpoint_weight <= 0.0f || pid->setpoint_weight >= 1.0f) {
        pid->setpoint_weight = 0.5f;
      }
    } else {
      (void)0;
    }
  }
}

void pid_set_setpoint_weight(PID_struct_t *pid, pid_float_t weight) {
  if (pid != NULL && weight >= 0.0f && weight <= 1.0f) {
    pid->setpoint_weight = weight;

    if (weight <= 0.0f) {
      pid->p_on = PID_P_ON_MEASUREMENT;
    } else if (weight >= 1.0f) {
      pid->p_on = PID_P_ON_ERROR;
    } else {
      pid->p_on = PID_P_ON_WEIGHTED;
    }
  }
}

void pid_set_mode(PID_struct_t *pid, PID_Mode_Enum_t mode,
                  pid_float_t bumpless_output) {
  if (pid != NULL) {
    if (mode == PID_MODE_AUTOMATIC && pid->mode == PID_MODE_MANUAL) {
      pid->integrator = clampf(bumpless_output, pid->out_min, pid->out_max);
      pid->prev_output = pid->integrator;
      pid->differentiator = 0.0f;
      pid->primed = False;
      pid->compute_initialized = False;
    }

    if (mode == PID_MODE_MANUAL) {
      pid->compute_initialized = False;
    }

    pid->mode = mode;
  }
}

void pid_register_tick_source(PID_struct_t *pid,
                              PID_TickSourceFn_t tick_source) {
  if (pid != NULL) {
    pid->tick_source = tick_source;
    pid->last_compute_ms = 0U;
    pid->compute_initialized = False;
  }
}

void pid_reset(PID_struct_t *pid) {
  if (pid != NULL) {
    pid->error = 0.0f;
    pid->integrator = 0.0f;
    pid->differentiator = 0.0f;
    pid->prev_measurement = 0.0f;
    pid->prev_output = clampf(0.0f, pid->out_min, pid->out_max);
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
    pid->prev_command_unsat = pid->prev_output;
#endif
    pid->primed = False;
    pid->compute_initialized = False;
    pid->last_compute_ms = 0U;
  }
}

pid_float_t pid_get_kp(const PID_struct_t *pid) {
  pid_float_t Kp = 0.0f;

  if (pid != NULL) {
    Kp = pid->Kp;
  }

  return Kp;
}

pid_float_t pid_get_ki(const PID_struct_t *pid) {
  pid_float_t Ki = 0.0f;

  if (pid != NULL) {
    Ki = pid->Ki;
  }

  return Ki;
}

pid_float_t pid_get_kd(const PID_struct_t *pid) {
  pid_float_t Kd = 0.0f;

  if (pid != NULL) {
    Kd = pid->Kd;
  }

  return Kd;
}

PID_Mode_Enum_t pid_get_mode(const PID_struct_t *pid) {
  PID_Mode_Enum_t mode = PID_MODE_MANUAL;

  if (pid != NULL) {
    mode = pid->mode;
  }

  return mode;
}

PID_Direction_Enum_t pid_get_direction(const PID_struct_t *pid) {
  PID_Direction_Enum_t direction = PID_DIRECT;

  if (pid != NULL) {
    direction = pid->direction;
  }

  return direction;
}

PID_POn_Enum_t pid_get_proportional_mode(const PID_struct_t *pid) {
  PID_POn_Enum_t p_on = PID_P_ON_ERROR;

  if (pid != NULL) {
    p_on = pid->p_on;
  }

  return p_on;
}

pid_float_t pid_get_setpoint_weight(const PID_struct_t *pid) {
  pid_float_t weight = 1.0f;

  if (pid != NULL) {
    weight = pid->setpoint_weight;
  }

  return weight;
}

pid_float_t pid_get_output(const PID_struct_t *pid) {
  pid_float_t output = 0.0f;

  if (pid != NULL) {
    output = pid->prev_output;
  }

  return output;
}

pid_float_t pid_get_error(const PID_struct_t *pid) {
  pid_float_t error = 0.0f;

  if (pid != NULL) {
    error = pid->error;
  }

  return error;
}

pid_float_t pid_get_integrator(const PID_struct_t *pid) {
  pid_float_t integrator = 0.0f;

  if (pid != NULL) {
    integrator = pid->integrator;
  }

  return integrator;
}

#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
pid_float_t pid_get_anti_windup_gain(const PID_struct_t *pid) {
  pid_float_t Kaw = 0.0f;

  if (pid != NULL) {
    Kaw = pid->Kaw;
  }

  return Kaw;
}
#endif

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/**
 * @brief Run one PID control step with supplied values.
 *
 * @param[in,out] pid Controller instance.
 * @param[in] setpoint Desired target value.
 * @param[in] measurement Current measured process value.
 *
 * @return Saturated and rate-limited controller output.
 */
static pid_float_t pid_calculate(PID_struct_t *pid, pid_float_t setpoint,
                           pid_float_t measurement) {
  pid_float_t output = pid->prev_output;

  if (pid->mode == PID_MODE_MANUAL) {
    pid->error = setpoint - measurement;
    pid->prev_measurement = measurement;
  } else {
    const pid_float_t dt = pid->sample_time;
    const pid_float_t dir = (pid_float_t)pid->direction;
    const pid_float_t error = setpoint - measurement;
    const pid_float_t d_measurement = measurement - pid->prev_measurement;
    const pid_float_t p_on_error_weight = pid->setpoint_weight;
    const pid_float_t p_on_measurement_weight = 1.0f - pid->setpoint_weight;
    const pid_float_t proportional = dir * pid->Kp * p_on_error_weight * error;

    pid->error = error;

    pid->integrator += dir * pid->Ki * dt * error;
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
    if (pid->primed) {
      pid->integrator +=
          pid->Kaw * (pid->prev_output - pid->prev_command_unsat) * dt;
    }
#endif

    if (p_on_measurement_weight > 0.0f && pid->primed) {
      pid->integrator -= dir * pid->Kp * p_on_measurement_weight * d_measurement;
    }

#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_CLAMP
    pid->integrator = clampf(pid->integrator, pid->out_min, pid->out_max);
#endif

    if (!pid->primed) {
      pid->differentiator = 0.0f;
    } else if (pid->tau > 0.0f) {
      pid->differentiator = (2.0f * dir * pid->Kd * (-d_measurement) +
                             (2.0f * pid->tau - dt) * pid->differentiator) /
                            (2.0f * pid->tau + dt);
    } else {
      pid->differentiator = -dir * pid->Kd * d_measurement / dt;
    }

    output = proportional + pid->integrator + pid->differentiator;
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
    const pid_float_t command_unsat = output;
#endif

    output = clampf(output, pid->out_min, pid->out_max);

    if (pid->rate_limit > 0.0f && pid->primed) {
      const pid_float_t max_step = pid->rate_limit * dt;
      const pid_float_t delta = output - pid->prev_output;

      if (delta > max_step) {
        output = pid->prev_output + max_step;
      } else if (delta < -max_step) {
        output = pid->prev_output - max_step;
      } else {
        (void)0;
      }
    }

    pid->prev_output = output;
    pid->prev_measurement = measurement;
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
    pid->prev_command_unsat = command_unsat;
#endif
    pid->primed = True;
  }

  return output;
}

/**
 * @brief Clamp a value into a closed interval.
 *
 * @param[in] v Value to clamp.
 * @param[in] lo Lower bound.
 * @param[in] hi Upper bound.
 *
 * @return v constrained to [lo, hi].
 */
static pid_float_t clampf(pid_float_t v, pid_float_t lo, pid_float_t hi) {
  pid_float_t result = v;

  if (v > hi) {
    result = hi;
  } else if (v < lo) {
    result = lo;
  } else {
    (void)0;
  }

  return result;
}

/**
 * @brief Convert milliseconds to seconds.
 *
 * @param[in] sample_time_ms Sample time in milliseconds.
 *
 * @return Sample time in seconds.
 */
static pid_float_t ms_to_seconds(uint32_t sample_time_ms) {
  return (pid_float_t)sample_time_ms / 1000.0f;
}

/**
 * @brief Convert seconds to milliseconds with nearest-integer rounding.
 *
 * @param[in] sample_time Sample time in seconds.
 *
 * @return Sample time rounded to milliseconds, or 0 for non-positive inputs.
 */
static uint32_t seconds_to_ms(pid_float_t sample_time) {
  uint32_t result = 0U;

  if (sample_time > 0.0f) {
    const pid_float_t sample_time_ms = sample_time * 1000.0f + 0.5f;

    if (sample_time_ms <= (pid_float_t)INT32_MAX) {
      result = (uint32_t)(int32_t)sample_time_ms;
    } else {
      result = UINT32_MAX;
    }
  }

  return result;
}

/*################################### END OF FILE
 * ######################################*/
