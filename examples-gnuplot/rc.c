/**
 * @file rc.c
 * @brief Pure-C OpenPID first-order RC plant simulation example.
 *
 * Simulates a PID controller driving an RC low-pass plant.
 *
 * --- RC parameters ---
 * R = 30000 ohm, C = 10.0 uF, tau ~300 ms, dt/tau ~0.33.
 * Setpoint steps from 0 to 500 at sample 20 (controlled by STEP_SETPOINT).
 *
 * The PID output is converted to voltage, the RC plant applies exact
 * exponential charge/discharge behavior, and the measured node is quantized
 * to 10-bit ADC resolution. This mirrors examples-embedded/Arduino/rc/rc.ino.
 *
 * Build and run from the repository root:
 *   gcc -std=c99 -Wall -Wextra -o examples-gnuplot/rc.exe src/open_pid.c
 * examples-gnuplot/rc.c -lm
 *   examples-gnuplot/rc.exe
 *
 * @copyright Copyright (c) 2026 Muhammad Hassaan Shah. All rights reserved.
 */

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

/*=======================================================================================
 * Includes
 *=======================================================================================*/

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "open_pid.h"
#include "gnuplot.h"

/*=======================================================================================
 * Private Defines
 *=======================================================================================*/

/** @brief Number of simulated PID samples. */
#define NUM_STEPS (150)

/** @brief Set to 1 for a delayed step from 0 to STEP_TARGET at STEP_INDEX.
 *  Leave at 0 for an immediate setpoint at STEP_TARGET.
 */
#define STEP_SETPOINT (1)

#if (STEP_SETPOINT)
/** @brief Sample index where the setpoint steps from 0 to STEP_TARGET. */
#define STEP_INDEX (20)
#endif

/** @brief Target setpoint value (unit: ADC counts 0-1023). */
#define STEP_TARGET (500.0f)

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

/* No private function prototypes. */

/*=======================================================================================
 * Public Functions
 *=======================================================================================*/

int main(void)
{
  pid_float_t Kp = 0.4f;
  pid_float_t Ki = 0.6f;
  pid_float_t Kd = 0.0f;
  pid_float_t Setpoint =
#if (STEP_SETPOINT)
      0.0f;
#else
      STEP_TARGET;
#endif
  pid_float_t Input_v = 0.0f;
  pid_float_t Input = 0.0f;
  pid_float_t Output = 0.0f;
  PID_struct_t myPID;

  pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, 0.1f, 0.0f, 255.0f);
  pid_set_derivative_filter(&myPID, 0.4f);
  pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

  const pid_float_t R = 30e3f;
  const pid_float_t C = 10e-6f;
  const pid_float_t tau = R * C;
  const pid_float_t dt = 0.1f;
  const pid_float_t pwm_to_v = 5.0f / 255.0f;
  const pid_float_t adc_per_volt = 1023.0f / 5.0f;

  printf("\n--- RC parameters ---\n");
  printf("R = %.0f ohm, C = %.1f uF, tau ~%.0f ms, dt/tau ~%.2f, well within sampling guidelines.\n",
         R, C * 1e6f, tau * 1000.0f, dt / tau);
  if (STEP_SETPOINT)
  {
    printf("Setpoint steps from 0 to %.0f at sample %d (controlled by STEP_SETPOINT).\n",
           STEP_TARGET, STEP_INDEX);
  }
  else
  {
    printf("Setpoint is fixed at %.0f from the start (STEP_SETPOINT undefined).\n", STEP_TARGET);
  }

  pid_float_t t[NUM_STEPS];
  pid_float_t setpoint_h[NUM_STEPS];
  pid_float_t input_h[NUM_STEPS];
  pid_float_t output_h[NUM_STEPS];

  for (int i = 0; i < NUM_STEPS; i++)
  {
    if (STEP_SETPOINT && i == STEP_INDEX)
    {
      Setpoint = STEP_TARGET;
    }

    Output = pid_update(&myPID);

    pid_float_t target_v = Output * pwm_to_v;
    Input_v += (target_v - Input_v) * (1.0f - expf(-dt / tau));

    Input = roundf(Input_v * adc_per_volt);

    t[i] = (pid_float_t)i;
    setpoint_h[i] = Setpoint;
    input_h[i] = Input;
    output_h[i] = Output;
    printf("step %3d  Setpoint=%7.3f  Output=%7.3f  Input=%7.3f\n", i, Setpoint, Output, Input);
  }

  FILE *gp = gnuplot_open("PID_RC");
  if (!gp)
  {
    return 1;
  }

  fprintf(gp, "set ylabel 'ADC reading (0-1023)'\n");
  fprintf(gp, "set y2label 'PWM (0-255)'\n");
  fprintf(gp, "set y2tics\n");
  fprintf(gp, "set y2range [0:255]\n");
  fprintf(gp, "set ytics nomirror\n");

  fprintf(gp, "plot '-' with lines lw 2 title 'Setpoint', "
              "'-' with lines lw 2 title 'Input', "
              "'-' with lines lw 1 dt 2 axes x1y2 title 'Output'\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], setpoint_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], input_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], output_h[i]);
  }
  fprintf(gp, "e\n");

  fflush(gp);
  GNUPLOT_PCLOSE(gp);
  return 0;
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/* No private functions. */

/*################################### END OF FILE
 * ######################################*/
