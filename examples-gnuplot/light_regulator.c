/**
 * @file light_regulator.c
 * @brief Pure-C OpenPID LED-LDR light regulator simulation example.
 *
 * Mirrors examples-embedded/Arduino/light_regulator/light_regulator.ino with the same
 * tuning, setpoint, output range, sample time, and derivative filter. The
 * simulated plant models LDR response lag plus fixed-seed sensor noise.
 *
 * Build and run from the repository root:
 *   gcc -std=c99 -Wall -Wextra -o examples-gnuplot/light_regulator.exe
 * src/open_pid.c examples-gnuplot/light_regulator.c
 *   examples-gnuplot/light_regulator.exe
 *
 * @copyright Copyright (c) 2026 Muhammad Hassaan Shah. All rights reserved.
 */

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

/*=======================================================================================
 * Includes
 *=======================================================================================*/

#include <stdio.h>
#include <stdlib.h>

#include "open_pid.h"
#include "gnuplot.h"

/*=======================================================================================
 * Private Defines
 *=======================================================================================*/

/** @brief Number of simulated PID samples. */
#define NUM_STEPS (1500)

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
  pid_float_t Kp = 2.5f;
  pid_float_t Ki = 6.0f;
  pid_float_t Kd = 0.3f;
  pid_float_t Setpoint = 500.0f;
  pid_float_t Output = 0.0f;
  pid_float_t Input = 0.0f;
  PID_struct_t myPID;

  pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, 0.01f, 0.0f, 255.0f);
  pid_set_derivative_filter(&myPID, 0.4f);
  pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);
  pid_float_t true_light = 0.0f;

  const pid_float_t response_gain = 0.005f; /* LDR response per 10ms sample */
  const pid_float_t pwm_to_adc = 1023.0f / 255.0f;

  srand(12345);

  pid_float_t t[NUM_STEPS];
  pid_float_t setpoint_h[NUM_STEPS];
  pid_float_t input_h[NUM_STEPS];
  pid_float_t output_h[NUM_STEPS];

  for (int i = 0; i < NUM_STEPS; i++)
  {
    Output = pid_update(&myPID);

    pid_float_t target_reading = Output * pwm_to_adc;
    true_light += (target_reading - true_light) * response_gain;

    pid_float_t noise = (pid_float_t)((rand() % 21) - 10);
    Input = true_light + noise;

    t[i] = (pid_float_t)i;
    setpoint_h[i] = Setpoint;
    input_h[i] = Input;
    output_h[i] = Output;
    printf("step %3d  Output=%7.3f  Input=%7.3f\n", i, Output, Input);
  }

  FILE *gp = gnuplot_open("PID_LightRegulator");
  if (!gp)
  {
    return 1;
  }

  fprintf(gp, "set ylabel 'LDR reading (0-1023)'\n");
  fprintf(gp, "set y2label 'LED PWM (0-255)'\n");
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
