/* Unit tests for src/open_pid.c. Build and run from the repo root:
 *   gcc -std=c99 -Wall -Wextra -o tests/test_pid.exe src/open_pid.c
 * tests/test_pid.c -lm && tests/test_pid.exe
 */
#include "open_pid.h"
#include <math.h>
#include <stdio.h>

static int failures = 0;
static uint32_t fake_tick_ms = 0;

#define CHECK(cond, msg)                                                       \
  do {                                                                         \
    if (!(cond)) {                                                             \
      printf("FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__);                   \
      failures++;                                                              \
    }                                                                          \
  } while (0)

#ifdef PID_USE_DOUBLE
#define APPROX(a, b, eps) (fabs((a) - (b)) <= (eps))
#else
#define APPROX(a, b, eps) (fabsf((a) - (b)) <= (eps))
#endif

static uint32_t fake_tick_source(void) { return fake_tick_ms; }

static pid_float_t update_with(PID_struct_t *pid, pid_float_t setpoint, pid_float_t input) {
  if (pid != NULL) {
    pid->setpoint_ref = &setpoint;
    pid->input_ref = &input;
  }

  return pid_update(pid);
}

static void test_init_defaults(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1.0f, 2.0f, 0.3f, 0.1f, -10.0f, 10.0f);

  CHECK(pid_get_mode(&pid) == PID_MODE_MANUAL, "starts in manual mode");
  CHECK(pid_get_direction(&pid) == PID_DIRECT, "defaults to direct action");
  CHECK(pid_get_proportional_mode(&pid) == PID_P_ON_ERROR,
        "defaults to proportional-on-error");
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 1.0f, 1e-6f),
        "defaults to full proportional-on-error weight");
  CHECK(APPROX(pid_get_kp(&pid), 1.0f, 1e-6f), "Kp stored");
  CHECK(APPROX(pid_get_ki(&pid), 2.0f, 1e-6f), "Ki stored");
  CHECK(APPROX(pid_get_kd(&pid), 0.3f, 1e-6f), "Kd stored");
  CHECK(APPROX(pid_get_output(&pid), 0.0f, 1e-6f), "output starts at 0");
  CHECK(APPROX(pid_get_integrator(&pid), 0.0f, 1e-6f),
        "integrator starts at 0");
}

static void test_null_pid_guards(void) {
  pid_init(NULL, NULL, NULL, NULL, 1.0f, 2.0f, 3.0f, 0.1f, 0.0f, 255.0f);
  pid_init_ms(NULL, NULL, NULL, NULL, 1.0f, 2.0f, 3.0f, 100u, 0.0f, 255.0f);
  pid_set_tunings(NULL, 1.0f, 2.0f, 3.0f);
  pid_set_derivative_filter(NULL, 0.1f);
  pid_set_sample_time(NULL, 0.1f);
  pid_set_sample_time_ms(NULL, 100u);
  pid_set_output_limits(NULL, 0.0f, 255.0f);
  pid_set_rate_limit(NULL, 1.0f);
  pid_set_direction(NULL, PID_REVERSE);
  pid_set_proportional_mode(NULL, PID_P_ON_MEASUREMENT);
  pid_set_setpoint_weight(NULL, 0.5f);
  pid_set_mode(NULL, PID_MODE_AUTOMATIC, 0.0f);
  pid_register_tick_source(NULL, fake_tick_source);
  pid_reset(NULL);

  CHECK(pid_get_sample_time_ms(NULL) == 0u,
        "NULL sample-time getter returns 0");
  CHECK(!pid_compute(NULL), "NULL compute returns false");
  CHECK(APPROX(pid_update(NULL), 0.0f, 1e-6f), "NULL update returns 0");
  CHECK(APPROX(pid_get_kp(NULL), 0.0f, 1e-6f), "NULL Kp getter returns 0");
  CHECK(APPROX(pid_get_ki(NULL), 0.0f, 1e-6f), "NULL Ki getter returns 0");
  CHECK(APPROX(pid_get_kd(NULL), 0.0f, 1e-6f), "NULL Kd getter returns 0");
  CHECK(pid_get_mode(NULL) == PID_MODE_MANUAL,
        "NULL mode getter returns manual");
  CHECK(pid_get_direction(NULL) == PID_DIRECT,
        "NULL direction getter returns direct");
  CHECK(pid_get_proportional_mode(NULL) == PID_P_ON_ERROR,
        "NULL proportional getter returns P-on-error");
  CHECK(APPROX(pid_get_setpoint_weight(NULL), 1.0f, 1e-6f),
        "NULL setpoint weight getter returns full P-on-error weight");
  CHECK(APPROX(pid_get_output(NULL), 0.0f, 1e-6f),
        "NULL output getter returns 0");
  CHECK(APPROX(pid_get_integrator(NULL), 0.0f, 1e-6f),
        "NULL integrator getter returns 0");
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
  pid_set_anti_windup_gain(NULL, 1.0f);
  CHECK(APPROX(pid_get_anti_windup_gain(NULL), 0.0f, 1e-6f),
        "NULL Kaw getter returns 0");
#endif
}

static void test_error_getter(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1.0f, 0.0f, 0.0f, 1.0f, -1000.0f, 1000.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  (void)update_with(&pid, 10.0f, 4.0f);
  CHECK(APPROX(pid_get_error(&pid), 6.0f, 1e-6f),
        "error getter reports setpoint minus input");
}

static void test_bound_update_uses_init_bindings(void) {
  PID_struct_t pid;
  pid_float_t setpoint = 10.0f;
  pid_float_t input = 0.0f;
  pid_float_t output = 0.0f;

  pid_init(&pid, &setpoint, &input, &output, 1.0f, 0.0f, 0.0f, 0.1f, 0.0f,
           100.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t returned = pid_update(&pid);
  CHECK(APPROX(returned, 10.0f, 1e-6f),
        "bound pid_update returns computed output");
  CHECK(APPROX(output, 10.0f, 1e-6f), "bound pid_update writes output_ref");

  output = -1.0f;
  pid_init(&pid, &setpoint, &input, NULL, 1.0f, 0.0f, 0.0f, 0.1f, 0.0f, 100.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  returned = pid_update(&pid);
  CHECK(APPROX(returned, 10.0f, 1e-6f),
        "pid_update returns output when output_ref is NULL");
  CHECK(APPROX(output, -1.0f, 1e-6f),
        "NULL output_ref leaves external output unchanged");
}

static void test_setTunings_rejects_negative(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1.0f, 1.0f, 1.0f, 0.1f, 0.0f, 100.0f);

  pid_set_tunings(&pid, -1.0f, 2.0f, 3.0f);
  CHECK(APPROX(pid_get_kp(&pid), 1.0f, 1e-6f),
        "negative Kp rejects the whole update");
  CHECK(APPROX(pid_get_ki(&pid), 1.0f, 1e-6f),
        "Ki left unchanged when Kp rejected");

  pid_set_tunings(&pid, 4.0f, 5.0f, 6.0f);
  CHECK(APPROX(pid_get_kp(&pid), 4.0f, 1e-6f), "valid tunings accepted");
  CHECK(APPROX(pid_get_kd(&pid), 6.0f, 1e-6f), "valid tunings accepted");
}

static void test_manual_mode_holds_output(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 5.0f, 1.0f, 0.1f, 0.1f, 0.0f, 100.0f);

  pid_float_t out1 = update_with(&pid, 50.0f, 0.0f);
  pid_float_t out2 = update_with(&pid, 90.0f, 0.0f);

  CHECK(APPROX(out1, 0.0f, 1e-6f), "manual mode returns held output");
  CHECK(APPROX(out2, 0.0f, 1e-6f), "manual mode ignores setpoint changes");
}

static void test_output_saturation(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 10.0f, 0.0f, 0.0f, 0.1f, 0.0f, 100.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t out_high = update_with(&pid, 1000.0f, 0.0f);
  CHECK(APPROX(out_high, 100.0f, 1e-6f), "output clamps to out_max");

  pid_float_t out_low = update_with(&pid, -1000.0f, 0.0f);
  CHECK(APPROX(out_low, 0.0f, 1e-6f), "output clamps to out_min");
}

static void test_set_output_limits_clamps_state(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 10.0f, 1.0f, 0.0f, 1.0f, 0.0f, 255.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  for (int i = 0; i < 50; i++) {
    (void)update_with(&pid, 1000.0f, 0.0f);
  }
  CHECK(APPROX(pid_get_output(&pid), 255.0f, 1e-3f),
        "output saturates before the limit change");

  pid_set_output_limits(&pid, 0.0f, 100.0f);
  CHECK(pid_get_integrator(&pid) <= 100.0f + 1e-3f,
        "integrator clamped down to the new out_max");
  CHECK(APPROX(pid_get_output(&pid), 100.0f, 1e-3f),
        "held output clamped to the new out_max");

  pid_set_output_limits(&pid, 200.0f, 100.0f);
  CHECK(APPROX(pid_get_output(&pid), 100.0f, 1e-3f),
        "invalid output limits are rejected");
}

static void test_rate_limit(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1000.0f, 0.0f, 0.0f, 1.0f, 0.0f, 100000.0f);
  pid_set_rate_limit(&pid, 10.0f); /* dt=1s -> max_step = 10 units/sample */
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t out1 =
      update_with(&pid, 0.0f, 0.0f); /* baseline, unlimited first sample */
  pid_float_t out2 =
      update_with(&pid, 1000.0f, 0.0f); /* wants to saturate; rate-limited */
  pid_float_t out3 =
      update_with(&pid, 1000.0f, 0.0f); /* still climbing at the capped rate */

  CHECK(APPROX(out1, 0.0f, 1e-3f), "baseline output");
  CHECK(APPROX(out2, 10.0f, 1e-3f),
        "first rate-limited step capped at max_step");
  CHECK(APPROX(out3, 20.0f, 1e-3f),
        "second rate-limited step advances by max_step again");
}

static void test_rate_limit_first_sample_unlimited(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1000.0f, 0.0f, 0.0f, 1.0f, 0.0f, 100000.0f);
  pid_set_rate_limit(&pid, 10.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  /* Huge error on the very first sample: priming must not be capped. */
  pid_float_t out1 = update_with(&pid, 1000.0f, 0.0f);
  CHECK(APPROX(out1, 100000.0f, 1e-3f),
        "first sample ignores the rate limit and saturates");
}

static void test_derivative_on_measurement_no_setpoint_kick(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 0.0f, 10.0f, 0.1f, -1000.0f, 1000.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t out1 = update_with(&pid, 0.0f, 0.0f);
  CHECK(APPROX(out1, 0.0f, 1e-6f),
        "first sample after auto-transfer has no derivative kick");

  /* Large setpoint step, measurement unchanged: derivative-on-measurement
   * must NOT react to this (that's the whole point vs. derivative-on-error). */
  pid_float_t out2 = update_with(&pid, 1000.0f, 0.0f);
  CHECK(APPROX(out2, 0.0f, 1e-3f),
        "setpoint step alone produces no derivative kick");

  /* Now the measurement itself moves: derivative SHOULD react. */
  pid_float_t out3 = update_with(&pid, 1000.0f, 1.0f);
  CHECK(APPROX(out3, -100.0f, 1e-2f),
        "derivative reacts to a real measurement change");
}

static void test_filtered_derivative_response(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 0.0f, 0.45f, 0.1f, -1000.0f, 1000.0f);
  pid_set_derivative_filter(&pid, 0.4f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t out1 = update_with(&pid, 0.0f, 0.0f);
  pid_float_t out2 = update_with(&pid, 0.0f, 1.0f);
  pid_float_t out3 = update_with(&pid, 0.0f, 1.0f);

  CHECK(APPROX(out1, 0.0f, 1e-6f), "filtered derivative primes at zero");
  CHECK(APPROX(out2, -1.0f, 1e-6f), "filtered derivative matches first step");
  CHECK(APPROX(out3, -0.7777778f, 1e-5f),
        "filtered derivative decays on a held measurement");
}

static void test_unfiltered_derivative(void) {
  /* Default tau == 0 exercises the no-filter branch: -Kd*dMeasurement/dt. */
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 0.0f, 0.5f, 0.1f, -1000.0f, 1000.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  (void)update_with(&pid, 0.0f, 0.0f);
  pid_float_t out = update_with(&pid, 0.0f, 1.0f);
  CHECK(APPROX(out, -5.0f, 1e-6f),
        "unfiltered derivative is -Kd*dMeasurement/dt on a measurement step");
}

static void test_derivative_filter_half_sample_degenerate(void) {
  /* tau == dt/2 zeroes the recursive smoothing term (2*tau - dt == 0), so the
   * filter collapses to an unfiltered derivative with no memory. Verify the
   * documented behavior rather than silently regressing it. */
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 0.0f, 0.5f, 0.1f, -1000.0f, 1000.0f);
  pid_set_derivative_filter(&pid, 0.05f); /* dt/2 */
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  (void)update_with(&pid, 0.0f, 0.0f);
  pid_float_t out1 = update_with(&pid, 0.0f, 1.0f); /* d_meas = 1 */
  pid_float_t out2 = update_with(&pid, 0.0f, 1.0f); /* d_meas = 0 */

  CHECK(APPROX(out1, -5.0f, 1e-5f),
        "half-sample filter behaves as unfiltered on a step");
  CHECK(APPROX(out2, 0.0f, 1e-5f),
        "half-sample filter keeps no recursive memory");
}

static void test_bumpless_transfer(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 100.0f);

  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 75.0f);
  CHECK(APPROX(pid_get_integrator(&pid), 75.0f, 1e-6f),
        "integrator seeded from nonzero bumpless_output");
  CHECK(APPROX(pid_get_output(&pid), 75.0f, 1e-6f),
        "output seeded from nonzero bumpless_output");

  /* Zero error immediately after transfer -> output must not jump. */
  pid_float_t out = update_with(&pid, 5.0f, 5.0f);
  CHECK(APPROX(out, 75.0f, 1e-3f), "zero error at transfer produces no bump");
}

static void test_auto_manual_auto_resets_derivative(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 0.0f, 10.0f, 0.1f, -1000.0f, 1000.0f);
  pid_set_derivative_filter(&pid, 0.4f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  (void)update_with(&pid, 0.0f, 0.0f);
  pid_float_t out = update_with(&pid, 0.0f, 1.0f);
  CHECK(out < 0.0f, "derivative term is active in automatic mode");

  pid_set_mode(&pid, PID_MODE_MANUAL, 0.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t out_after = update_with(&pid, 0.0f, 0.0f);
  CHECK(APPROX(out_after, 0.0f, 1e-6f),
        "re-entering automatic mode clears the derivative state");
}

#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_CLAMP
static void test_anti_windup_clamps_integrator(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 100.0f, 0.0f, 1.0f, 0.0f, 10.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t out = 0.0f;
  for (int i = 0; i < 1000; i++) {
    out = update_with(&pid, 1000.0f, 0.0f); /* permanent large error */
  }

  CHECK(APPROX(out, 10.0f, 1e-3f), "output stays saturated, not overshooting");
  CHECK(pid_get_integrator(&pid) <= 10.0f + 1e-3f,
        "integrator never exceeds out_max");
  CHECK(pid_get_integrator(&pid) >= 10.0f - 1e-3f,
        "integrator sits at the clamp, not far beyond");
}
#endif

#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
static void test_back_calculation_windup_without_kaw(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 100.0f, 0.0f, 1.0f, 0.0f, 10.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);
  /* Kaw defaults to 0: no anti-windup correction of any kind in this mode. */

  pid_float_t out = 0.0f;
  for (int i = 0; i < 1000; i++) {
    out = update_with(&pid, 1000.0f, 0.0f); /* permanent large error */
  }

  CHECK(APPROX(out, 10.0f, 1e-3f),
        "output still saturates, even though the integrator doesn't");
  CHECK(pid_get_integrator(&pid) > 1000.0f,
        "with Kaw=0, the integrator winds up far past out_max - no anti-windup "
        "at all in this mode");
}

static void test_back_calculation_bounds_integrator(void) {
  /* The Kaw correction is itself a discrete recurrence with multiplier
   * (1 - Kaw*dt); it only converges when |1 - Kaw*dt| < 1, i.e.
   * 0 < Kaw*dt < 2. Kaw=0.5 with dt=1 here is comfortably inside that -
   * an over-aggressive Kaw (e.g. Kaw*dt > 2) makes the correction term
   * itself oscillate and diverge, which is a real failure mode of this
   * method distinct from plain windup. */
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 100.0f, 0.0f, 1.0f, 0.0f, 10.0f);
  pid_set_anti_windup_gain(&pid, 0.5f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t integrator_at_30 = 0.0f;
  pid_float_t out = 0.0f;
  for (int i = 0; i < 100; i++) {
    out = update_with(&pid, 1000.0f, 0.0f); /* permanent large error */
    if (i == 29)
      integrator_at_30 = pid_get_integrator(&pid);
  }

  CHECK(APPROX(out, 10.0f, 1e-3f), "output saturates");
  CHECK(APPROX(pid_get_integrator(&pid), integrator_at_30, 1.0f),
        "integrator converges to a fixed value and stays there (verified: "
        "settles at ~200010 by "
        "iteration 30 and doesn't move again), rather than growing every step "
        "forever");
  CHECK(pid_get_integrator(&pid) < 1.0e6f,
        "...orders of magnitude below where Kaw=0 reaches over the same number "
        "of iterations");
}

static void test_set_anti_windup_gain_rejects_negative(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1.0f, 1.0f, 1.0f, 0.1f, 0.0f, 100.0f);
  CHECK(APPROX(pid_get_anti_windup_gain(&pid), 0.0f, 1e-6f),
        "Kaw defaults to 0");

  pid_set_anti_windup_gain(&pid, 5.0f);
  CHECK(APPROX(pid_get_anti_windup_gain(&pid), 5.0f, 1e-6f), "Kaw accepted");

  pid_set_anti_windup_gain(&pid, -1.0f);
  CHECK(APPROX(pid_get_anti_windup_gain(&pid), 5.0f, 1e-6f),
        "negative Kaw is rejected, prior value kept");
}

#endif

static void test_sustained_saturation_sign_flip_recovery(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1.0f, 100.0f, 0.0f, 1.0f, 0.0f, 10.0f);
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_BACK_CALCULATION
  pid_set_anti_windup_gain(&pid, 0.5f);
#endif
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  for (int i = 0; i < 25; i++) {
    (void)update_with(&pid, 1000.0f, 0.0f);
  }
  CHECK(APPROX(pid_get_output(&pid), 10.0f, 1e-3f),
        "sustained positive error saturates at out_max");

  for (int i = 0; i < 25; i++) {
    (void)update_with(&pid, -1000.0f, 0.0f);
  }

  CHECK(APPROX(pid_get_output(&pid), 0.0f, 1e-3f),
        "opposing sustained error recovers to out_min");
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_CLAMP
  /* Clamp mode never lets the integrator escape the output range. Back
   * calculation deliberately does allow it to wind past out_max to reach the
   * saturated-command equilibrium, so only clamp is checked here. */
  CHECK(pid_get_integrator(&pid) >= -1e-3f &&
            pid_get_integrator(&pid) <= 10.0f + 1e-3f,
        "anti-windup keeps integrator bounded through the sign flip");
#endif
}

static void test_runtime_sample_time_change(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 1.0f, 0.0f, 1.0f, -1000.0f,
           1000.0f); /* Ki=1, dt=1.0 */
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  update_with(&pid, 10.0f,
              0.0f); /* integrator += Ki*dt*error = 1*1.0*10 = 10 */
  CHECK(APPROX(pid_get_integrator(&pid), 10.0f, 1e-3f),
        "integral step at dt=1.0");

  pid_set_sample_time(&pid,
                      0.1f); /* 10x faster loop, no gain rescaling needed */
  update_with(&pid, 10.0f, 0.0f); /* integrator += 1*0.1*10 = 1 -> 11 total */
  CHECK(APPROX(pid_get_integrator(&pid), 11.0f, 1e-3f),
        "new dt takes effect immediately without rescaling Kp/Ki/Kd");

  pid_set_sample_time(&pid, 0.0f);
  CHECK(APPROX(pid.sample_time, 0.1f, 1e-6f), "zero sample_time is rejected");
  pid_set_sample_time(&pid, -5.0f);
  CHECK(APPROX(pid.sample_time, 0.1f, 1e-6f),
        "negative sample_time is rejected");
}

static void test_compute_self_sampling(void) {
  PID_struct_t pid;
  pid_float_t setpoint = 10.0f;
  pid_float_t input = 0.0f;
  pid_float_t output = -1.0f;

  pid_init(&pid, &setpoint, &input, &output, 1.0f, 0.0f, 0.0f, 0.1f, 0.0f,
           100.0f);
  pid_register_tick_source(&pid, fake_tick_source);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  fake_tick_ms = 0U;
  CHECK(pid_compute(&pid), "first pid_compute call runs immediately");
  CHECK(APPROX(output, 10.0f, 1e-6f),
        "first pid_compute output matches pid_update");

  pid_float_t held = output;
  CHECK(!pid_compute(&pid), "same tick is gated");
  CHECK(APPROX(output, held, 1e-6f), "gated compute leaves output unchanged");

  fake_tick_ms = 99U;
  CHECK(!pid_compute(&pid), "before sample time is gated");

  fake_tick_ms = 100U;
  CHECK(pid_compute(&pid), "sample time boundary allows compute");
  CHECK(APPROX(output, 10.0f, 1e-6f),
        "boundary compute output matches expectation");

  pid_set_mode(&pid, PID_MODE_MANUAL, 0.0f);
  fake_tick_ms = 200U;
  CHECK(!pid_compute(&pid), "manual mode does not compute");
}

static void test_tick_source_re_registration_resets(void) {
  PID_struct_t pid;
  pid_float_t setpoint = 10.0f;
  pid_float_t input = 0.0f;
  pid_float_t output = -1.0f;

  pid_init(&pid, &setpoint, &input, &output, 1.0f, 0.0f, 0.0f, 0.1f, 0.0f,
           100.0f);
  pid_register_tick_source(&pid, fake_tick_source);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  fake_tick_ms = 100U;
  CHECK(pid_compute(&pid), "first compute at tick 100 runs");
  CHECK(!pid_compute(&pid), "subsequent same-tick compute is gated");

  /* Re-registering must reset the gating state so compute runs again. */
  pid_register_tick_source(&pid, fake_tick_source);
  CHECK(pid_compute(&pid), "re-registered tick source computes immediately");
}

static void test_compute_large_tick_jump_no_catchup(void) {
  PID_struct_t pid;
  pid_float_t setpoint = 10.0f;
  pid_float_t input = 0.0f;
  pid_float_t output = -1.0f;

  pid_init(&pid, &setpoint, &input, &output, 0.0f, 1.0f, 0.0f, 0.1f, -1000.0f,
           1000.0f);
  pid_register_tick_source(&pid, fake_tick_source);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  fake_tick_ms = 0U;
  CHECK(pid_compute(&pid), "first compute runs at tick 0");
  CHECK(APPROX(pid_get_integrator(&pid), 1.0f, 1e-6f),
        "first compute advances the integrator once");

  fake_tick_ms = 1000U;
  CHECK(pid_compute(&pid), "large tick jump still computes once");
  CHECK(APPROX(pid_get_integrator(&pid), 2.0f, 1e-6f),
        "large tick jump does not trigger catch-up steps");
  CHECK(APPROX(output, 2.0f, 1e-6f),
        "output reflects a single control update after the jump");

  CHECK(!pid_compute(&pid), "same large tick remains gated");
}

static void test_millisecond_wrappers_match_seconds_api(void) {
  PID_struct_t pid_sec;
  PID_struct_t pid_ms;

  pid_init(&pid_sec, NULL, NULL, NULL, 1.5f, 0.8f, 0.25f, 0.1f, 0.0f, 100.0f);
  pid_init_ms(&pid_ms, NULL, NULL, NULL, 1.5f, 0.8f, 0.25f, 100u, 0.0f, 100.0f);

  CHECK(pid_get_sample_time_ms(&pid_ms) == 100u,
        "pid_init_ms stores the expected sample time");

  pid_set_mode(&pid_sec, PID_MODE_AUTOMATIC, 0.0f);
  pid_set_mode(&pid_ms, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t out_sec_1 = update_with(&pid_sec, 10.0f, 2.0f);
  pid_float_t out_ms_1 = update_with(&pid_ms, 10.0f, 2.0f);
  CHECK(APPROX(out_sec_1, out_ms_1, 1e-6f),
        "pid_init_ms matches pid_init output");

  pid_set_sample_time(&pid_sec, 0.25f);
  pid_set_sample_time_ms(&pid_ms, 250u);
  CHECK(pid_get_sample_time_ms(&pid_ms) == 250u,
        "pid_set_sample_time_ms updates the stored time");

  pid_float_t out_sec_2 = update_with(&pid_sec, 12.0f, 3.0f);
  pid_float_t out_ms_2 = update_with(&pid_ms, 12.0f, 3.0f);
  CHECK(APPROX(out_sec_2, out_ms_2, 1e-6f),
        "pid_set_sample_time_ms matches pid_set_sample_time");

  pid_set_sample_time_ms(&pid_ms, 0u);
  CHECK(pid_get_sample_time_ms(&pid_ms) == 250u,
        "zero sample_time_ms is rejected");
}

static void test_proportional_on_measurement(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 2.0f, 0.0f, 0.0f, 1.0f, -1000.0f,
           1000.0f); /* Kp=2, Ki=Kd=0 */
  pid_set_proportional_mode(&pid, PID_P_ON_MEASUREMENT);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  CHECK(pid_get_proportional_mode(&pid) == PID_P_ON_MEASUREMENT,
        "proportional mode set");
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 0.0f, 1e-6f),
        "P-on-M sets zero setpoint weight");

  /* First sample after transfer: measurement delta is not yet meaningful,
   * so P-on-M must not react to it (mirrors the derivative-priming rule). */
  pid_float_t out1 = update_with(&pid, 10.0f, 0.0f);
  CHECK(APPROX(out1, 0.0f, 1e-6f),
        "no P-on-M contribution on the priming sample");

  /* A setpoint jump alone (measurement unchanged) must NOT move the output -
   * that's the entire point of proportional-on-measurement. */
  pid_float_t out2 = update_with(&pid, 500.0f, 0.0f);
  CHECK(APPROX(out2, 0.0f, 1e-3f),
        "setpoint jump alone produces no P-on-M response");

  /* A measurement jump, by contrast, should produce -Kp*dMeasurement. */
  pid_float_t out3 = update_with(&pid, 500.0f, 5.0f);
  CHECK(APPROX(out3, -10.0f, 1e-2f),
        "measurement jump drives -Kp*dMeasurement into the output");
}

static void test_setpoint_weighting(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 2.0f, 0.0f, 0.0f, 1.0f, -1000.0f,
           1000.0f);
  pid_set_setpoint_weight(&pid, 0.25f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  CHECK(pid_get_proportional_mode(&pid) == PID_P_ON_WEIGHTED,
        "intermediate weight selects weighted proportional mode");
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 0.25f, 1e-6f),
        "setpoint weight stored");

  pid_float_t out1 = update_with(&pid, 10.0f, 0.0f);
  CHECK(APPROX(out1, 5.0f, 1e-6f),
        "weighted mode applies partial proportional-on-error kick");

  pid_float_t out2 = update_with(&pid, 500.0f, 0.0f);
  CHECK(APPROX(out2, 250.0f, 1e-6f),
        "setpoint-only jump scales by the configured error weight");

  pid_float_t out3 = update_with(&pid, 500.0f, 5.0f);
  CHECK(APPROX(out3, 240.0f, 1e-6f),
        "measurement change applies the remaining P-on-measurement weight");

  pid_set_setpoint_weight(&pid, -0.1f);
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 0.25f, 1e-6f),
        "negative setpoint weight is rejected");

  pid_set_setpoint_weight(&pid, 1.1f);
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 0.25f, 1e-6f),
        "setpoint weight above one is rejected");

  pid_set_proportional_mode(&pid, PID_P_ON_ERROR);
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 1.0f, 1e-6f),
        "P-on-error mode restores full setpoint weight");

  pid_set_proportional_mode(&pid, PID_P_ON_MEASUREMENT);
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 0.0f, 1e-6f),
        "P-on-measurement mode clears setpoint weight");

  pid_set_proportional_mode(&pid, PID_P_ON_WEIGHTED);
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 0.5f, 1e-6f),
        "weighted mode selected directly uses a 50/50 default weight");

  pid_set_setpoint_weight(&pid, 0.25f);
  pid_set_proportional_mode(&pid, PID_P_ON_WEIGHTED);
  CHECK(APPROX(pid_get_setpoint_weight(&pid), 0.25f, 1e-6f),
        "weighted mode preserves an existing intermediate weight");
}

static void test_weighted_proportional_with_i_and_d(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 2.0f, 1.0f, 0.5f, 1.0f, -1000.0f,
           1000.0f);
  pid_set_setpoint_weight(&pid, 0.25f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  (void)update_with(&pid, 0.0f, 0.0f);

  pid_float_t out1 = update_with(&pid, 10.0f, 0.0f);
  pid_float_t out2 = update_with(&pid, 10.0f, 5.0f);

  CHECK(pid_get_proportional_mode(&pid) == PID_P_ON_WEIGHTED,
        "weighted mode stays selected with I and D enabled");
  CHECK(APPROX(out1, 15.0f, 1e-6f),
        "weighted P/I/D output matches the first step");
  CHECK(APPROX(out2, 7.5f, 1e-6f),
        "weighted P/I/D output matches the measurement step");
}

static void test_setpoint_weighting_runtime_kp_change(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 2.0f, 0.0f, 0.0f, 1.0f, -1000.0f,
           1000.0f);
  pid_set_setpoint_weight(&pid, 0.25f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  (void)update_with(&pid, 10.0f, 0.0f);
  pid_float_t out1 = update_with(&pid, 10.0f, 10.0f);
  CHECK(APPROX(out1, -15.0f, 1e-6f),
        "weighted P-on-M contribution is banked in the output sum");

  pid_set_tunings(&pid, 4.0f, 0.0f, 0.0f);
  pid_float_t out2 = update_with(&pid, 10.0f, 10.0f);
  CHECK(APPROX(out2, -15.0f, 1e-6f),
        "runtime Kp change does not rescale already banked P-on-M output");
}

static void test_reset(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1.0f, 1.0f, 1.0f, 0.1f, 0.0f, 100.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 50.0f);
  update_with(&pid, 60.0f, 40.0f);

  pid_reset(&pid);

  CHECK(APPROX(pid_get_integrator(&pid), 0.0f, 1e-6f),
        "reset clears the integrator");
  CHECK(APPROX(pid_get_output(&pid), 0.0f, 1e-6f),
        "reset clears the held output");
  CHECK(pid_get_mode(&pid) == PID_MODE_AUTOMATIC, "reset does not change mode");
}

static void test_direction_reverse(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 1.0f, 0.0f, 0.0f, 1.0f, -100.0f, 100.0f);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t out_direct = update_with(&pid, 10.0f, 0.0f);
  CHECK(APPROX(out_direct, 10.0f, 1e-6f),
        "direct action: positive error -> positive output");

  pid_reset(&pid);
  pid_set_direction(&pid, PID_REVERSE);
  pid_float_t out_reverse = update_with(&pid, 10.0f, 0.0f);
  CHECK(APPROX(out_reverse, -10.0f, 1e-6f),
        "reverse action: positive error -> negative output");
}

static void test_reverse_direction_derivative(void) {
  PID_struct_t pid;
  pid_init(&pid, NULL, NULL, NULL, 0.0f, 0.0f, 10.0f, 0.1f, -1000.0f, 1000.0f);
  pid_set_direction(&pid, PID_REVERSE);
  pid_set_mode(&pid, PID_MODE_AUTOMATIC, 0.0f);

  (void)update_with(&pid, 0.0f, 0.0f);
  pid_float_t out = update_with(&pid, 0.0f, 1.0f);
  CHECK(APPROX(out, 100.0f, 1e-2f),
        "reverse direction flips the derivative sign");
}

int main(void) {
  test_init_defaults();
  test_null_pid_guards();
  test_bound_update_uses_init_bindings();
  test_setTunings_rejects_negative();
  test_manual_mode_holds_output();
  test_output_saturation();
  test_set_output_limits_clamps_state();
  test_rate_limit();
  test_rate_limit_first_sample_unlimited();
  test_derivative_on_measurement_no_setpoint_kick();
  test_filtered_derivative_response();
  test_unfiltered_derivative();
  test_derivative_filter_half_sample_degenerate();
  test_bumpless_transfer();
  test_auto_manual_auto_resets_derivative();
  test_sustained_saturation_sign_flip_recovery();
#if PID_ANTIWINDUP_METHOD == PID_ANTIWINDUP_CLAMP
  test_anti_windup_clamps_integrator();
#else
  test_back_calculation_windup_without_kaw();
  test_back_calculation_bounds_integrator();
  test_set_anti_windup_gain_rejects_negative();
#endif
  test_runtime_sample_time_change();
  test_compute_self_sampling();
  test_tick_source_re_registration_resets();
  test_compute_large_tick_jump_no_catchup();
  test_millisecond_wrappers_match_seconds_api();
  test_proportional_on_measurement();
  test_setpoint_weighting();
  test_weighted_proportional_with_i_and_d();
  test_setpoint_weighting_runtime_kp_change();
  test_reset();
  test_direction_reverse();
  test_reverse_direction_derivative();
  test_error_getter();

  if (failures == 0) {
    printf("All tests passed.\n");
    return 0;
  }
  printf("%d test(s) failed.\n", failures);
  return 1;
}
