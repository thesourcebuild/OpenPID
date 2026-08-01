# OpenPID Library

OpenPID (src/open_pid.h, src/open_pid.c) is a standalone C99 PID library with no Arduino runtime, no C++, and no framework dependencies. The controller uses a caller-supplied fixed sample time, so it works cleanly with any microcontroller (AVR, ARM Cortex-M, RISC-V etc.), desktop simulations, and control loops driven from either a main loop or a timer interrupt.

## Features

| Feature | Detail |
|---|---|
| **Pure C99** | Written in C99 standard. |
| **Coding Standards** | MISRA 2012 + MISRA 2023 amendments, verified via PVS-Studio static analysis. |
| **Static allocation** | User provides the `PID_struct_t` — no heap, no malloc. |
| **Multi-platform** | Works on Windows, Linux/macOS, and Microcontrollers platforms running bare-metal or RTOS. |
| **Bound variable references** | `pid_init()` binds setpoint/input/output pointers once; no per-call argument passing. |
| **Derivative-on-measurement** | No derivative kick on setpoint changes. |
| **Proportional setpoint weighting** | `pid_set_proportional_mode()` and `pid_set_setpoint_weight()` support P-on-error, P-on-measurement, or a blend of both. |
| **Filtered derivative** | Adjustable low-pass filter via `pid_set_derivative_filter()`. |
| **Output saturation** | Clamp output to configurable `out_min`/`out_max` range. |
| **Slew-rate limiting** | `pid_set_rate_limit()` caps output change per sample. |
| **Integrator anti-windup** | Compile-time selectable: clamp or back-calculation (`PID_ANTIWINDUP_METHOD`). |
| **Back-calculation gain (Kaw)** | Tune the windup correction when using back-calculation mode. |
| **Bumpless transfer** | `pid_set_mode()` seeds integrator from the current output for glitch-free manual/auto switching. |
| **Runtime tuning** | Kp, Ki, Kd, direction, sample time, and limits all changeable while running. |
| **Self-gating with `pid_compute()`** | Arduino-like convenience: pass a tick source and call freely; the library gates on sample time. |
| **ISR safe** | Works directly in a timer interrupt — no internal clock reads. |

## Credits

Motivated and inspired from awesome work by **[br3ttb/Arduino-PID-Library](https://github.com/br3ttb/Arduino-PID-Library)** :

- **[br3ttb/Arduino-PID-Library](https://github.com/br3ttb/Arduino-PID-Library)**
  by Brett Beauregard - the original C++ `PID` class. MIT licensed, version 1.2.1. His blog write-up below is genuinely
  one of the best explanations of practical PID control, well
  worth the read:
  - Blog write-up: <http://brettbeauregard.com/blog/2011/04/improving-the-beginners-pid-introduction/>
  - Function docs: <http://playground.arduino.cc/Code/PIDLibrary>

## Project hierarchy

```
src/               - library source (open_pid.h, open_pid.c)
examples-embedded/ - firmware / embedded .ino sketches
  Arduino/         - Arduino .ino sketches
examples-gnuplot/  - plain-C gnuplot-assisted mirrors of examples-embedded/
examples-matlab/   - MATLAB mirrors of examples-embedded/ plus a pid_controller.m port
tests/             - unit test suite
scripts/           - Windows build/run helpers
```

## PID Introduction

See [docs/pid_introduction.md](docs/pid_introduction.md) for the full PID overview, including `Setpoint`, `Input`, `Output`, the `Kp`/`Ki`/`Kd` terms, sampling time, and the control-loop warning note.

### Usage: periodic interrupt vs. main loop

`pid_update()` is clockless: it reads the variables bound in `pid_init()`and never
touches a clock, so it works equally well called directly from a periodic
timer interrupt (the textbook place for a real
control loop) or from a main-loop scheduler gated by your own tick check
(`examples-embedded/Arduino/*.ino` and `examples-gnuplot/*.c` both use the latter pattern).

Sampling time (`sample_time`) is the interval between PID control updates. The PID computes a new Output once every `sample_time` seconds, and holds it until the next update. It sets the pace of the controller.

In a PID loop, it is how often the controller:

- reads Input
- compares it to Setpoint
- updates Output

Example:
sampling time = 100 ms means the PID runs every 0.1 seconds.

Smaller sampling time:

- faster response
- more CPU load

Larger sampling time:

- slower response
- can reduce control quality

If you do drive it from an ISR:

- Keep the ISR short and deterministic. Avoid Serial, allocation, and too much blocking calls inside the ISR.
- `PID_struct_t` has no built-in locking. Don't touch the same `PID_struct_t` from both the
  ISR and the main loop without a critical section around the main-loop side
  (e.g. `noInterrupts()`/`interrupts()` on Arduino) - a multi-byte float
  read/write mid-ISR can tear on 8-bit targets.
- Keep `sample_time` equal to the ISR's actual period; if the timer period
  changes, update it with `pid_set_sample_time()`.
- If you latch the measurement in the ISR and call `pid_update()` from the main loop, the main-loop iteration must finish before the next ISR fires. If it doesn't, `pid_update()` runs slower than sample_time, the integrator accumulates with the wrong dt, and control degrades. The only real fix when the main loop can't keep up is to run `pid_update()` directly in the ISR itself — but only if the float math fits the ISR's time budget (measure it with a scope). Alternatively, use a dedicated timer ISR at the control rate, decoupled from the main loop entirely.

If your application already works in milliseconds, use the convenience
wrappers instead of converting at each call:

- `pid_init_ms(...)`
- `pid_set_sample_time_ms(...)`
- `pid_get_sample_time_ms(...)`

They convert once internally and still run the controller math in seconds.

For fixed-step sampling, call `pid_update()` at your sample rate:

```c
Output = pid_update(&myPID);
```

If you want Arduino-style self-gated sampling, register a tick source and call
`pid_compute()` instead of `pid_update()`:

```c
pid_register_tick_source(&myPID, my_get_tick_ms);
pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, dt, 0.0f, 255.0f);
if (pid_compute(&myPID)) {
  analogWrite(PIN_OUTPUT, (int)Output);
}
```

### Proportional setpoint weighting

OpenPID supports the three proportional modes described in Brett Beauregard's
P-on-Measurement notes:

```c
pid_set_proportional_mode(&myPID, 
PID_P_ON_ERROR); /* weight = 1.0 */

pid_set_proportional_mode(&myPID, PID_P_ON_MEASUREMENT); /* weight = 0.0 */

pid_set_proportional_mode(&myPID, PID_P_ON_WEIGHTED);    /* default weight = 0.5 */
pid_set_setpoint_weight(&myPID, 0.25f);                  /* 25% P-on-error, 75% P-on-measurement */
```

`PID_P_ON_ERROR` and `PID_P_ON_MEASUREMENT` keep their original behavior.
Weights between `0.0` and `1.0` blend proportional-on-error and
proportional-on-measurement in the same output-sum style used by the Arduino PID
library.

## Examples

### Arduino sketches

**Prerequisite:** Arduino IDE or PlatformIO with the library installed.

Copy or symlink the root `OpenPID/` folder (which contains `examples, src and library.properties e.t.c`) into your Arduino libraries directory:

| Platform | Path |
|---|---|
| Windows | `C:\Users\<user>\Documents\Arduino\libraries\OpenPID\` |
| Linux   | `~/Arduino/libraries/OpenPID/` |

After installing, open the Arduino IDE.

  1. Navigate to **File → Examples → OpenPID → rc**.
  2. Select your board and COM port.
  3. Upload.
  4. Open Serial Plotter for graph view or Serial Monitor for serial traces at `115200` baud.

Also, if you have placed the `OpenPID` files at the `Arduino libraries directory` you can open any sketch from `examples-embedded/Arduino/` in the Arduino IDE as well and upload to your board.

Open Tools > Serial Plotter to watch `Setpoint`, `Input`, and `Output` live.

The built-in LED toggles every `pid_update()` call, giving a visual
heartbeat at the sample rate.

- `basic/basic.ino` — basic analog input → PWM output loop
- `light_regulator/light_regulator.ino` — real LED + LDR hardware
  loop, holds a target light level via PID-controlled PWM brightness
- `rc/rc.ino` — simulated or real RC plant (set `PID_RC_SIMULATION`)
- `rc_ladder_2nd_order/rc_ladder_2nd_order.ino` — 2nd-order RC ladder
  plant with macro-controlled immediate or delayed step response
- `rlc_2nd_order/rlc_2nd_order.ino` — simulated RLC plant with
  visible 2nd-order ringing
- `adaptive_tunings/adaptive_tunings.ino` — switches between
  aggressive and conservative gains depending on distance to setpoint
- `p_on_measurement/p_on_measurement.ino` — proportional-on-measurement mode for smoother
  setpoint response; the C/MATLAB mirrors also compare weighted setpoint behavior
- `relay_output/relay_output.ino` — time-proportioning control
  for ON/OFF actuators (relays, SSRs)

### C examples

**Prerequisite:** [GNUplot](http://www.gnuplot.info/) installed and on `PATH`.

Each `examples-gnuplot/*.c` file drives a small simulated plant in place of the
`analogRead()`/`analogWrite()`/relay+sensor hardware the corresponding sketch
uses, and pipes the run into gnuplot for a live plot. Build them
against the OpenPID library and run any of them, e.g.:

```
scripts\build-helpers\build.bat gcc examples
build\gcc\windows\binaries\basic.exe
```

Gnuplot is expected at `C:\Program Files\gnuplot\bin\gnuplot.exe` on
Windows, or `gnuplot` on `PATH` elsewhere — override with
`-DGNUPLOT_CMD="\"...\""` if yours lives somewhere else.

`light_regulator.c`'s simulated plant models both the LDR's response
lag and fixed-seed sensor noise, since that noise is the actual reason the
sketch turns on `pid_set_derivative_filter()`. If you're tuning any of these examples:
`tau == sample_time/2` doesn't just filter weakly, it exactly zeroes the
filter's recursive smoothing term, so it silently stops filtering at all —
see the note on `pid_set_derivative_filter()` in `src/open_pid.h`.

### MATLAB examples

**Prerequisite:** MATLAB (or GNU Octave, with partial compatibility).

`examples-matlab/*.m` drive the same simulated plants and print the same
per-step values as their `examples-gnuplot/*.c` counterparts, using MATLAB's
native `plot`/`yyaxis`/`stairs` instead of gnuplot. Run them from that
directory, for example `basic`, once `examples-matlab/` is your current folder
or on the MATLAB path. MATLAB's RNG and C's `rand()` do not produce the same
sequence, even from the same seed.

Only `basic` gets a `pid()`-based version (`basic_official.m`).
MATLAB's `pid` object is a fixed-parameter LTI object built around
`feedback()`/`connect()`/`step()` — it has no notion of retuning
mid-simulation (`adaptive_tunings`), no proportional setpoint weighting
(`p_on_measurement`), and relay/time-proportioning control (`relay_output`) is a
nonlinear hybrid scheme outside what a linear closed loop can represent.

## Building

See [docs/how_to_build.md](docs/how_to_build.md) for the full build guide covering all toolchains, compile-time tuning, and output layouts.

### Windows - automatic (recommended)

```cmd
:: build everything (auto-selects MSVC or MinGW)
scripts\build-helpers\build.bat

:: build + run unit tests
scripts\build-helpers\build.bat run-tests

:: build examples-gnuplot programs
scripts\build-helpers\build.bat examples

scripts\build-helpers\build.bat clean

scripts\build-helpers\build.bat help
```

`scripts\build-helpers\build.bat` searches for `cl.exe` first (and tries to locate and source `vcvars64.bat` automatically for VS 2019/2022 in all editions). It falls back to MinGW GCC if MSVC is not found.

### Linux / macOS - automatic

```bash
chmod +x scripts/build-helpers/build.sh

# build everything
./scripts/build-helpers/build.sh

# build + run unit tests
./scripts/build-helpers/build.sh run-tests

# build examples-gnuplot programs
./scripts/build-helpers/build.sh examples

./scripts/build-helpers/build.sh clean

./scripts/build-helpers/build.sh help
```

### GNU Make (GCC / MinGW / Clang)

```bash
# Windows (MinGW - must pass CC=gcc explicitly)
mingw32-make CC=gcc PLATFORM=windows
mingw32-make CC=gcc PLATFORM=windows run-tests
mingw32-make CC=gcc PLATFORM=windows examples
mingw32-make CC=gcc PLATFORM=windows clean

# Linux / macOS
make
make run-tests
make examples
make clean
make distclean

# Cross-compile for Windows from Linux host/target OS
make CC=x86_64-w64-mingw32-gcc PLATFORM=windows

# Cross-compile for ARM target (Linux) from Linux host/target OS
make CC=arm-linux-gnueabihf-gcc

# Cross-compile for ARM bare-metal from Linux host/target OS
# will only generate a static library for ARM microcontrollers
make CC=arm-none-eabi-gcc PLATFORM=embedded-baremetal
```

### MSVC / NMake

Open a Visual Studio x64 Native Tools Command Prompt (or run `vcvars64.bat`) then:

```cmd
nmake /f Makefile.nmake              :: build all
nmake /f Makefile.nmake lib          :: library only
nmake /f Makefile.nmake shared       :: shared library only
nmake /f Makefile.nmake tests        :: unit test binary only
nmake /f Makefile.nmake run-tests    :: build + run unit tests
nmake /f Makefile.nmake examples     :: build examples-gnuplot programs
nmake /f Makefile.nmake clean
nmake /f Makefile.nmake distclean
nmake /f Makefile.nmake help
```

### CMake

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DOPENPID_BUILD_TESTS=ON -DOPENPID_BUILD_EXAMPLES=ON
cmake --build build

# Common targets (depend on enabled options):
#   OpenPID, test_pid, basic, adaptive_tunings, light_regulator, p_on_measurement,
#   rc, rc_ladder_2nd_order, rlc_2nd_order, relay_output
# Output libraries: OpenPID shared library under `build/<platform>/libs/`
```

Build and run any of the plain-C examples after building, e.g.:

```cmd
scripts\build-helpers\build.bat gcc examples
build\gcc\windows\binaries\basic.exe
```

Each example expects `gnuplot.exe` at `C:\Program Files\gnuplot\bin\gnuplot.exe` on Windows, or `gnuplot` on `PATH` elsewhere. Override with `-DGNUPLOT_CMD="\"...\""` if yours lives somewhere else.

## API Reference

See [src/open_pid.h](src/open_pid.h) for the full API.

## Contributions

Contributions of all sizes are warmly welcome!. Please feel free to:

- Report issues using [the issue guide](docs/create_a_issue.md)
- Submit pull requests
- Improve documentation
- Suggest new features
- Start a discussion

Let's make the library better for everyone.

---

## License

MIT License — see ['LICENSE'](LICENSE) file and source file headers.

---

## Author

Muhammad Hassaan Shah

- GitHub: [@thesourcebuild](https://github.com/thesourcebuild)
- Project: [github.com/thesourcebuild/OpenPID](https://github.com/thesourcebuild/OpenPID)
