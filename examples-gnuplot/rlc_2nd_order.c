/**
 * @file rlc_2nd_order.c
 * @brief Pure-C OpenPID second-order RLC plant simulation example.
 *
 * Simulates a PID controller driving a second-order RLC low-pass plant. The
 * plant is sub-stepped internally at 1 ms for numerical stability while the
 * PID controller still runs at the configured 100 ms sample time.
 *
 * Build and run from the repository root:
 *   gcc -std=c99 -Wall -Wextra -o examples-gnuplot/rlc_2nd_order.exe
 * src/open_pid.c examples-gnuplot/rlc_2nd_order.c -lm
 *   examples-gnuplot/rlc_2nd_order.exe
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
#define NUM_STEPS (400)

/** @brief Local PI constant for portable C99 builds. */
#define PID_EXAMPLE_PI (3.14159265358979323846f)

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
  pid_float_t Kp = 0.5f;
  pid_float_t Ki = 1.0f;
  pid_float_t Kd = 0.3f;
  pid_float_t Setpoint = 500.0f;
  pid_float_t Vc = 0.0f;
  pid_float_t I_L = 0.0f;
  pid_float_t Input = 0.0f;
  pid_float_t Output = 0.0f;
  PID_struct_t myPID;

  pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, 0.1f, 0.0f, 255.0f);
  pid_set_derivative_filter(&myPID, 0.4f);
  pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

  const pid_float_t R = 1000.0f;
  const pid_float_t L = 200.0f;
  const pid_float_t C = 470e-6f;

  const pid_float_t w0 = 1.0f / sqrtf(L * C);
  const pid_float_t zeta = (R / 2.0f) * sqrtf(C / L);
  const pid_float_t dt = 0.1f;

  const pid_float_t sub_dt = 0.001f;
  const int substeps = (int)(dt / sub_dt);

  const pid_float_t pwm_to_v = 5.0f / 255.0f;
  const pid_float_t adc_per_volt = 1023.0f / 5.0f;

  srand(12345);

  pid_float_t t[NUM_STEPS];
  pid_float_t setpoint_h[NUM_STEPS];
  pid_float_t input_h[NUM_STEPS];
  pid_float_t output_h[NUM_STEPS];

  for (int i = 0; i < NUM_STEPS; i++)
  {
    Output = pid_update(&myPID);
    pid_float_t Vin = Output * pwm_to_v;

    for (int j = 0; j < substeps; j++)
    {
      I_L += ((Vin - Vc - R * I_L) / L) * sub_dt;
      Vc += (I_L / C) * sub_dt;
    }

    pid_float_t noise = (pid_float_t)((rand() % 21) - 10);
    Input = Vc * adc_per_volt + noise;

    t[i] = (pid_float_t)i;
    setpoint_h[i] = Setpoint;
    input_h[i] = Input;
    output_h[i] = Output;

    if (i < 10 || (i < 50 && i % 5 == 0) || i % 10 == 0)
    {
      printf("step %3d  Output=%7.3f  Input=%7.3f  Vc=%.3f\n", i, Output, Input,
             Vc);
    }
  }

  FILE *gp = gnuplot_open("PID_RC_2nd_Order");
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

  printf("\n--- RLC parameters ---\n");
  printf("R = %.0f ohm, L = %.1f H, C = %.1f uF\n", R, L, C * 1e6f);
  printf("Natural frequency w0 = %.1f rad/s  (f = %.1f Hz)\n", w0,
         w0 / (2.0f * PID_EXAMPLE_PI));
  printf("Damping ratio zeta = %.3f  (%s)\n", zeta,
         zeta < 1.0f ? "underdamped - will overshoot"
                     : "overdamped - no overshoot");

  return 0;
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/* No private functions. */

/*################################### END OF FILE
 * ######################################*/
