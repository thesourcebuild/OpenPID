/**
 * @file open_pid.h
 * @brief Public API for the OpenPID controller library.
 *
 * OpenPID provides a standalone C99 PID controller with fixed-step execution,
 * derivative-on-measurement, proportional setpoint weighting, output limiting,
 * optional rate limiting, runtime tuning changes, and selectable anti-windup.
 *
 * @copyright Copyright (c) 2026 Muhammad Hassaan Shah. All rights reserved.
 */

#ifndef OPENPID_H
#define OPENPID_H

/* C++ detection */
#ifdef __cplusplus
extern "C"
{
#endif

  /*=======================================================================================
   * Includes
   *=======================================================================================*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*=======================================================================================
 * Public Type Alias
 *=======================================================================================*/

/** @brief Configurable floating-point type. Define PID_USE_DOUBLE to use double. */
#ifndef PID_USE_DOUBLE
  typedef float pid_float_t;
#else
typedef double pid_float_t;
#endif

/*=======================================================================================
 * Public Defines
 *=======================================================================================*/

/** @defgroup OPENPID_Defines OpenPID Defines
 *  @{
 */

/** @brief Clamp the integrator to the output range on every update. */
#define PID_ANTIWINDUP_CLAMP (0)

/** @brief Feed the previous saturation error back into the integrator through
 * Kaw. Unlike clamp, the integrator is not bounded by the output range and may
 * settle outside it while saturated. The returned output never goes out of bounds.
 * It's only the integrator state (and the pre-clamp command) that can leave the range in back-calculation mode. */
#define PID_ANTIWINDUP_BACK_CALCULATION (1)

/** @brief Compile-time selected anti-windup method. */
#ifndef PID_ANTIWINDUP_METHOD
#define PID_ANTIWINDUP_METHOD PID_ANTIWINDUP_CLAMP
#endif

  /** @} */

  /*=======================================================================================
   * Public Macros
   *=======================================================================================*/

  /** @defgroup OPENPID_Macros OpenPID Macros
   *  @{
   */

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(OPENPID_SHARED)
#if defined(BUILD_LIB_SHARED)
#define OPENPID_API __declspec(dllexport)
#else
#define OPENPID_API __declspec(dllimport)
#endif
#else
#define OPENPID_API
#endif
#elif defined(OPENPID_SHARED) && defined(__GNUC__)
#define OPENPID_API __attribute__((visibility("default")))
#else
#define OPENPID_API
#endif

/* Boolean value constants with explicit cast for MISRA compliance. */
#ifndef True
#define True ((bool)1)
#endif
#ifndef False
#define False ((bool)0)
#endif

  /** @} */

  /*=======================================================================================
   * Public Types
   *=======================================================================================*/

  /** @defgroup OPENPID_Types OpenPID Types
   *  @{
   */

  /**
   * @brief Controller operating mode.
   */
  typedef enum
  {
    /**< Hold the previous output and skip PID calculation. */
    PID_MODE_MANUAL = 0,

    /**< Run PID calculation on each pid_update() call. */
    PID_MODE_AUTOMATIC = 1
  } PID_Mode_Enum_t;

  /**
   * @brief Controller action direction.
   */
  typedef enum
  {
    PID_DIRECT = 1,  /**< Positive error increases the output. */
    PID_REVERSE = -1 /**< Positive error decreases the output. */
  } PID_Direction_Enum_t;

  /**
   * @brief Proportional term placement.
   */
  typedef enum
  {
    PID_P_ON_ERROR = 0, /**< Classic proportional-on-error behavior. */
    PID_P_ON_MEASUREMENT =
        1, /**< Smoother setpoint response using measurement changes. */
    PID_P_ON_WEIGHTED =
        2 /**< Blend proportional-on-error and proportional-on-measurement. */
  } PID_POn_Enum_t;

  /**
   * @brief PID controller instance state and configuration.
   */
  typedef uint32_t (*PID_TickSourceFn_t)(void);

  typedef struct
  {
    PID_TickSourceFn_t tick_source;  /**< Optional tick source for pid_compute(). */
    const pid_float_t *setpoint_ref; /**< Bound setpoint variable for pid_update() and
                                  pid_compute(). */
    const pid_float_t *input_ref;    /**< Bound input variable for pid_update() and
                                  pid_compute(). */
    pid_float_t *output_ref;         /**< Optional bound output variable for pid_update() and
                                  pid_compute(). */

    pid_float_t Kp; /**< Proportional gain, stored as a positive user-facing value. */
    pid_float_t Ki; /**< Integral gain in per-second units. */
    pid_float_t Kd; /**< Derivative gain in second units. */

    pid_float_t tau; /**< Derivative low-pass filter time constant in seconds; 0
                  disables filtering. */

    pid_float_t out_min; /**< Minimum saturated output. */
    pid_float_t out_max; /**< Maximum saturated output. */

    pid_float_t rate_limit; /**< Maximum output slew rate in output-units per second; 0
                         disables limiting. */

    pid_float_t sample_time; /**< Fixed controller sample time in seconds. */

#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
    pid_float_t Kaw; /**< Back-calculation anti-windup gain. */
#endif

    PID_Direction_Enum_t direction; /**< Direct or reverse controller action. */
    PID_Mode_Enum_t mode;           /**< Manual or automatic mode. */
    PID_POn_Enum_t p_on;            /**< Proportional term placement mode. */
    pid_float_t setpoint_weight;    /**< Proportional setpoint weight, 0.0..1.0. */

    uint32_t last_compute_ms; /**< Last timestamp used by pid_compute(). */

    pid_float_t error;            /**< Current control error (setpoint - measurement). */
    pid_float_t integrator;       /**< Current integral accumulator. */
    pid_float_t differentiator;   /**< Current derivative term/filter state. */
    pid_float_t prev_measurement; /**< Previous process measurement. */
    pid_float_t prev_output;      /**< Previous returned output. */
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
    pid_float_t prev_command_unsat; /**< Previous pre-saturation output command. */
#endif

    bool compute_initialized; /**< True after the first time-gated compute call. */
    bool primed;              /**< False until the first pid_update() after init, reset, or
                                 auto-transfer. */
  } PID_struct_t;

  /** @} */

  /*=======================================================================================
   * External Data Variables
   *=======================================================================================*/

  /** @defgroup OPENPID_ExternVars OpenPID External Variables
   *  @{
   */

  /* No public external data variables. */

  /** @} */

  /*=======================================================================================
   * Public Function Prototypes
   *=======================================================================================*/

  /** @defgroup OPENPID_Functions OpenPID Public Functions
   *  @{
   */

  /**
   * @brief Initialize a PID controller using a sample time in seconds.
   *
   * Initializes tuning, limits, default mode, proportional mode, direction, and
   * internal state. Negative gains are clamped to 0. Invalid output limits fall
   * back to 0..255. Invalid sample times fall back to 1 second.
   *
   * @param[in,out] pid Controller instance to initialize.
   * @param[in] setpoint Bound setpoint variable, required by pid_update() and
   * pid_compute().
   * @param[in] input Bound input variable, required by pid_update() and
   * pid_compute().
   * @param[in,out] output Optional bound output variable, or NULL to use only the
   * return value.
   * @param[in] Kp Proportional gain.
   * @param[in] Ki Integral gain in per-second units.
   * @param[in] Kd Derivative gain in second units.
   * @param[in] sample_time Fixed update period in seconds.
   * @param[in] out_min Minimum saturated output.
   * @param[in] out_max Maximum saturated output.
   *
   * @warning pid must point to a valid PID_struct_t instance.
   */
  OPENPID_API void pid_init(PID_struct_t *pid, const pid_float_t *setpoint,
                            const pid_float_t *input, pid_float_t *output, pid_float_t Kp,
                            pid_float_t Ki, pid_float_t Kd, pid_float_t sample_time,
                            pid_float_t out_min, pid_float_t out_max);

  /**
   * @brief Initialize a PID controller using a sample time in milliseconds.
   *
   * Convenience wrapper around pid_init(). Internally the controller still stores
   * and uses sample time in seconds.
   *
   * @param[in,out] pid Controller instance to initialize.
   * @param[in] setpoint Bound setpoint variable, required by pid_update() and
   * pid_compute().
   * @param[in] input Bound input variable, required by pid_update() and
   * pid_compute().
   * @param[in,out] output Optional bound output variable, or NULL to use only the
   * return value.
   * @param[in] Kp Proportional gain.
   * @param[in] Ki Integral gain in per-second units.
   * @param[in] Kd Derivative gain in second units.
   * @param[in] sample_time_ms Fixed update period in milliseconds.
   * @param[in] out_min Minimum saturated output.
   * @param[in] out_max Maximum saturated output.
   *
   * @warning pid must point to a valid PID_struct_t instance.
   */
  OPENPID_API void pid_init_ms(PID_struct_t *pid, const pid_float_t *setpoint,
                               const pid_float_t *input, pid_float_t *output, pid_float_t Kp,
                               pid_float_t Ki, pid_float_t Kd, uint32_t sample_time_ms,
                               pid_float_t out_min, pid_float_t out_max);

  /**
   * @brief Run one PID control step using the bound input variables.
   *
   * The caller must invoke this function once per configured sample time. The
   * function reads the setpoint and input pointers supplied to pid_init(). If an
   * output pointer was supplied, the computed output is written back through it.
   * In manual mode, the function updates measurement history and returns the
   * held previous output without running the PID calculation.
   *
   * @param[in,out] pid Controller instance.
   *
   * @return Saturated and rate-limited controller output.
   *
   * @warning setpoint and input pointers must have been supplied to pid_init().
   * @warning pid must not be modified concurrently from another context without
   *          external synchronization.
   */
  OPENPID_API pid_float_t pid_update(PID_struct_t *pid);

  /**
   * @brief Run the controller only when the configured sample time has elapsed.
   *
   * Like Arduino's PID::Compute(), this can be called as often as you want.
   * It returns true only when enough time has passed since the last successful
   * compute. When an output pointer is bound, the new output is written through
   * it. In manual mode, or if no tick source is registered, it returns false.
   *
   * @param[in,out] pid Controller instance.
   * @return true when a new output was computed, false otherwise.
   *
   * @warning pid must not be modified concurrently from another context without
   *          external synchronization.
   */
  OPENPID_API bool pid_compute(PID_struct_t *pid);

  /**
   * @brief Update Kp, Ki, and Kd at runtime.
   *
   * If any gain is negative, the whole update is rejected and prior tunings are
   * left unchanged.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] Kp Proportional gain.
   * @param[in] Ki Integral gain in per-second units.
   * @param[in] Kd Derivative gain in second units.
   */
  OPENPID_API void pid_set_tunings(PID_struct_t *pid, pid_float_t Kp, pid_float_t Ki,
                                   pid_float_t Kd);

  /**
   * @brief Set the derivative low-pass filter time constant.
   *
   * A value of 0 disables derivative filtering. Negative values are ignored.
   * Avoid tau exactly equal to sample_time / 2 because that removes the recursive
   * smoothing term from the bilinear filter.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] tau Filter time constant in seconds.
   */
  OPENPID_API void pid_set_derivative_filter(PID_struct_t *pid, pid_float_t tau);

  /**
   * @brief Change the fixed controller sample time in seconds.
   *
   * Kp, Ki, and Kd are stored in physical units and sample time is applied in
   * pid_update(), so no gain rescaling is needed when this changes. Values <= 0
   * are ignored.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] sample_time Fixed update period in seconds.
   */
  OPENPID_API void pid_set_sample_time(PID_struct_t *pid, pid_float_t sample_time);

  /**
   * @brief Change the fixed controller sample time in milliseconds.
   *
   * Convenience wrapper around pid_set_sample_time(). Values of 0 are ignored.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] sample_time_ms Fixed update period in milliseconds.
   */
  OPENPID_API void pid_set_sample_time_ms(PID_struct_t *pid,
                                          uint32_t sample_time_ms);

  /**
   * @brief Get the current sample time rounded to the nearest millisecond.
   *
   * @param[in] pid Controller instance.
   *
   * @return Current fixed update period in milliseconds.
   */
  OPENPID_API uint32_t pid_get_sample_time_ms(const PID_struct_t *pid);

  /**
   * @brief Set the output saturation range.
   *
   * If out_min >= out_max, the request is ignored. Existing output and integrator
   * state are clamped into the new range.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] out_min Minimum saturated output.
   * @param[in] out_max Maximum saturated output.
   */
  OPENPID_API void pid_set_output_limits(PID_struct_t *pid, pid_float_t out_min,
                                         pid_float_t out_max);

#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
  /**
   * @brief Set the back-calculation anti-windup gain.
   *
   * Negative values are ignored. A value of 0 disables the back-calculation
   * correction.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] Kaw Back-calculation anti-windup gain.
   */
  OPENPID_API void pid_set_anti_windup_gain(PID_struct_t *pid, pid_float_t Kaw);
#endif

  /**
   * @brief Set the output slew-rate limit.
   *
   * Values <= 0 disable rate limiting.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] rate_limit Maximum output change in output-units per second.
   */
  OPENPID_API void pid_set_rate_limit(PID_struct_t *pid, pid_float_t rate_limit);

  /**
   * @brief Set direct or reverse controller action.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] direction Controller direction.
   */
  OPENPID_API void pid_set_direction(PID_struct_t *pid,
                                     PID_Direction_Enum_t direction);

  /**
   * @brief Select proportional-on-error, proportional-on-measurement, or weighted behavior.
   *
   * PID_P_ON_ERROR sets the setpoint weight to 1.0. PID_P_ON_MEASUREMENT sets
   * it to 0.0. PID_P_ON_WEIGHTED uses an existing intermediate weight, or 0.5
   * if the current weight is still at either endpoint.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] p_on Proportional mode.
   */
  OPENPID_API void pid_set_proportional_mode(PID_struct_t *pid,
                                             PID_POn_Enum_t p_on);

  /**
   * @brief Set proportional setpoint weighting.
   *
   * A weight of 1.0 is pure proportional-on-error, 0.0 is pure
   * proportional-on-measurement, and intermediate values blend the two.
   * Values outside 0.0..1.0 are ignored.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] weight Setpoint weight in the inclusive range 0.0..1.0.
   */
  OPENPID_API void pid_set_setpoint_weight(PID_struct_t *pid, pid_float_t weight);

  /**
   * @brief Switch between manual and automatic mode.
   *
   * Entering automatic mode from manual mode seeds the integrator and previous
   * output from bumpless_output, then primes measurement history on the next
   * pid_update().
   *
   * @param[in,out] pid Controller instance.
   * @param[in] mode Requested controller mode.
   * @param[in] bumpless_output Output value used to seed automatic mode.
   */
  OPENPID_API void pid_set_mode(PID_struct_t *pid, PID_Mode_Enum_t mode,
                                pid_float_t bumpless_output);

  /**
   * @brief Register the tick source used by pid_compute().
   *
   * Pass a function that returns the current time in milliseconds. Call this
   * once before using pid_compute(), or again to swap timing sources.
   *
   * @param[in,out] pid Controller instance.
   * @param[in] tick_source Function returning the current time in milliseconds.
   */
  OPENPID_API void pid_register_tick_source(PID_struct_t *pid,
                                            PID_TickSourceFn_t tick_source);

  /**
   * @brief Reset controller history and dynamic state.
   *
   * Tunings, limits, direction, proportional mode, anti-windup settings, and mode
   * are left unchanged.
   *
   * @param[in,out] pid Controller instance.
   */
  OPENPID_API void pid_reset(PID_struct_t *pid);

  /**
   * @brief Get the configured proportional gain.
   *
   * @param[in] pid Controller instance.
   *
   * @return Proportional gain.
   */
  OPENPID_API pid_float_t pid_get_kp(const PID_struct_t *pid);

  /**
   * @brief Get the configured integral gain.
   *
   * @param[in] pid Controller instance.
   *
   * @return Integral gain.
   */
  OPENPID_API pid_float_t pid_get_ki(const PID_struct_t *pid);

  /**
   * @brief Get the configured derivative gain.
   *
   * @param[in] pid Controller instance.
   *
   * @return Derivative gain.
   */
  OPENPID_API pid_float_t pid_get_kd(const PID_struct_t *pid);

  /**
   * @brief Get the current controller mode.
   *
   * @param[in] pid Controller instance.
   *
   * @return Current mode.
   */
  OPENPID_API PID_Mode_Enum_t pid_get_mode(const PID_struct_t *pid);

  /**
   * @brief Get the current controller direction.
   *
   * @param[in] pid Controller instance.
   *
   * @return Current direction.
   */
  OPENPID_API PID_Direction_Enum_t pid_get_direction(const PID_struct_t *pid);

  /**
   * @brief Get the current proportional mode.
   *
   * @param[in] pid Controller instance.
   *
   * @return Current proportional mode.
   */
  OPENPID_API PID_POn_Enum_t pid_get_proportional_mode(const PID_struct_t *pid);

  /**
   * @brief Get the configured proportional setpoint weight.
   *
   * @param[in] pid Controller instance.
   *
   * @return Setpoint weight, or 1.0 for NULL.
   */
  OPENPID_API pid_float_t pid_get_setpoint_weight(const PID_struct_t *pid);

  /**
   * @brief Get the last output returned by pid_update().
   *
   * @param[in] pid Controller instance.
   *
   * @return Last controller output.
   */
  OPENPID_API pid_float_t pid_get_output(const PID_struct_t *pid);

  /**
   * @brief Get the current control error.
   *
   * @param[in] pid Controller instance.
   *
   * @return Current error (setpoint - measurement).
   */
  OPENPID_API pid_float_t pid_get_error(const PID_struct_t *pid);

  /**
   * @brief Get the current integral accumulator.
   *
   * @param[in] pid Controller instance.
   *
   * @return Current integrator value.
   */
  OPENPID_API pid_float_t pid_get_integrator(const PID_struct_t *pid);

#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
  /**
   * @brief Get the configured back-calculation anti-windup gain.
   *
   * @param[in] pid Controller instance.
   *
   * @return Back-calculation anti-windup gain.
   */
  OPENPID_API pid_float_t pid_get_anti_windup_gain(const PID_struct_t *pid);
#endif

  /** @} */

#ifdef __cplusplus
}
#endif

#endif /* OPENPID_H */

/*################################### END OF FILE
 * ######################################*/
