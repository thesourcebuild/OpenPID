# PID Light Regulator

## Block diagram

![PID Light Regulator](assets/images/blockdiagram_pid_light_regulator.png)

## Circuit Diagram

![Proteus RC / LDR Regulator Model](assets/images/proteus_RC_LDR_requlator_simulator.jpg)

In Proteus, the LED/LDR pair is modeled using an RC low-pass filter (resistor + capacitor) which has the same first-order response as the optical feedback loop. This lets you test the PID without real hardware.

For real-world testing you can use either:

- **RC circuit**: `D3 → resistor → RC node → A0`, `RC node → capacitor → GND` (set `PID_RC_SIMULATION 0` in `rc.ino`)
- **LED + LDR circuit**: `D3 → 220Ω → LED anode`, `LED cathode → GND`; `+5V → LDR → A0 → 10kΩ → GND` (use `light_regulator.ino`)

## Gnuplot

![PID Light Regulator Plot](assets/images/plot_gnuplot_pid_light_regulator.png)

| Trace | Description | Scale |
|-------|-------------|-------|
| **Setpoint** (purple, solid line) | The target LDR reading — the light level you want the PID to hold. Set in code as `Setpoint = 500`. | Left axis: 0–1023 (ADC counts) |
| **Input** (green, solid line, noisy, converging to 500) | The simulated LDR reading: a first-order photoconductive lag model + fixed-seed pseudo-random noise (±10 ADC counts). The line converges toward the Setpoint. | Left axis: 0–1023 (ADC counts) |
| **Output** (blue, dashed line, separate scale) | The PID's computed control effort (LED PWM brightness, 0–255). It settles at whatever value keeps Input at Setpoint. | Right axis: 0–255 (PWM duty cycle) |

Setpoint and Input share the left axis because they are the same physical quantity (LDR reading). Output is on its own right axis because it controls a different physical quantity (LED brightness / PWM).

## Source

- **Arduino sketch**: `examples-embedded/Arduino/light_regulator/light_regulator.ino` — real hardware closed-loop system (LED + LDR).
- **C simulation**: `examples-gnuplot/light_regulator.c` — mirrors the sketch's logic but models the LED-LDR plant.
- **MATLAB simulation**: `examples-matlab/light_regulator.m` — equivalent MATLAB port.
