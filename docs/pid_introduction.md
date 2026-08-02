# PID Introduction

A PID (Proportional-Integral-Derivative) controller is a feedback control loop that continuously calculates an error value as the difference between a desired `Setpoint` and a measured `Input`, then applies a correction `Output` based on three terms.

## Signal Roles

- `Setpoint` is the target value you want the system to reach and hold.
- `Input` is the measured value coming back from the plant or sensor.
- `Output` is the controller command produced by the PID algorithm and sent to the actuator or plant.

The PID controller continuously compares `Setpoint` and `Input`, then adjusts `Output` to reduce the error between them.

## Terms

- **Kp (Proportional):** the bigger the number the harder the controller pushes. Accounts for present values of the error (e.g. if the error is large and positive, the control variable will be large and negative). Determines the immediate strength of the control response. A higher value causes the controller to react more aggressively to the current error.

- **Ki (Integral):** Manages historical error. The SMALLER the number (except for 0, which turns it off) the more quickly the controller reacts to load changes, but the increased risk of oscillations. Accounts for past values of the error (e.g. if the output is not sufficient to reduce the size of the error, the control variable will accumulate over time, causing the controller to apply a stronger action).

- **Kd (Derivative):** Predicts future behavior. The bigger the number the more the controller dampens oscillations (to the point where performance can be hindered). Accounts for possible future values of the error, based on its current rate of change.

These three gains work together to drive the `Input` toward the `Setpoint` while balancing response speed, stability, and steady-state accuracy.

## System Response

A control system can respond in different ways depending on the tuning:

- **Underdamped:** fast response, but it overshoots and may oscillate before settling.
- **Critically damped:** the fastest response without overshoot.
- **Overdamped:** stable, but slower to reach the `Setpoint`.
- **Unstable:** the `Output` diverges instead of settling.

Good PID tuning usually aims for a response that is fast enough without excessive overshoot or oscillation.

## Sampling Time

`sample_time` is the interval between PID control updates. It determines how often the controller reads the Input, compares it with the Setpoint, and updates the Output. The PID computes a new `Output` once every sample_time seconds, and holds it until the next update. It sets the pace of the controller. A shorter sampling time makes the controller react faster, while a longer one slows the response.

If the plant changes too much within one sample period, the controller can react too late and lose smooth control.

> **Note:** sample_time sets how often the PID updates its Output. If it is too large relative to the plant’s response time i.e (If the plant changes too much within a single sample period), the PID controller may react too late i.e cannot react in time, overshoot, bang-bang oscillation, or wind up the integrator before it gets another chance to correct.

## Anti-Windup

When the `Output` saturates at `out_min`/`out_max` while the error stays high,
the integral term keeps accumulating — "integrator windup" — so on recovery the
controller overshoots. OpenPID selects the anti-windup method at compile time
via `PID_ANTIWINDUP_METHOD`:

- **Clamp (default):** the integrator is clamped to the output range on every
  update. Predictable — `pid_get_integrator()` always stays within
  `[out_min, out_max]` — but the controller must unwind from the clamp point
  before it can act again.

- **Back-calculation (Kaw):** the previous saturation error is fed back into
  the integrator through `Kaw`; nothing is clamped. The integrator settles to
  whatever value makes the *unsaturated* command equal the saturated output,
  which can legitimately sit outside the output range (for example below
  `out_min` when the proportional term alone exceeds `out_max`). Recovery is
  typically faster, but the integrator state is no longer bounded by the output
  limits. The returned output never goes out of bounds. It's only the integrator state (and the pre-clamp command) that can leave the range in back-calculation mode.

Both methods converge to a finite integrator equilibrium — neither winds up
without bound — but only clamp guarantees the integrator stays inside the
output range.

### Common Failure Modes

- Bang-bang oscillation: `Output` slams between min and max because each correction overshoots.
- Integral windup: the integrator accumulates error during the long sample interval, causing a large overshoot when it finally releases.
- Loss of control: the PID effectively sees the plant as an on/off system.
