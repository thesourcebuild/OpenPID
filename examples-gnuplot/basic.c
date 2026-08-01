/**
 * @file basic.c
 * @brief Pure-C OpenPID basic simulation example.
 *
 * Mirrors examples-embedded/Arduino/basic/basic.ino with the same tuning, setpoint,
 * output range, and sample time. A simulated first-order plant replaces
 * analogRead()/analogWrite(), and the result is plotted with gnuplot.
 *
 * Build and run from the repository root:
 *   gcc -std=c99 -Wall -Wextra -o examples-gnuplot/basic.exe src/open_pid.c
 * examples-gnuplot/basic.c examples-gnuplot/basic.exe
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

#include "open_pid.h"
#include "gnuplot.h"

/*=======================================================================================
 * Private Defines
 *=======================================================================================*/

/** @brief Number of simulated PID samples. */
#define NUM_STEPS (150)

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
  pid_float_t Kp = 2.0f;
  pid_float_t Ki = 5.0f;
  pid_float_t Kd = 1.0f;
  pid_float_t Setpoint = 100.0f;
  pid_float_t Input = 0.0f;
  pid_float_t Output = 0.0f;
  PID_struct_t myPID;

  pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, 0.1f, 0.0f, 255.0f);
  pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);
  const pid_float_t plant_gain = 0.05f;

  pid_float_t t[NUM_STEPS];
  pid_float_t setpoint_h[NUM_STEPS];
  pid_float_t input_h[NUM_STEPS];
  pid_float_t output_h[NUM_STEPS];

  for (int i = 0; i < NUM_STEPS; i++)
  {
    Output = pid_update(&myPID);
    Input += (Output - Input) * plant_gain;

    t[i] = (pid_float_t)i;
    setpoint_h[i] = Setpoint;
    input_h[i] = Input;
    output_h[i] = Output;
    printf("step %3d  Output=%7.3f  Input=%7.3f\n", i, Output, Input);
  }

  FILE *gp = gnuplot_open("PID_Basic");
  if (!gp)
  {
    return 1;
  }

  fprintf(gp, "plot '-' with lines lw 2 title 'Setpoint', "
              "'-' with lines lw 2 title 'Input', "
              "'-' with lines lw 1 dt 2 title 'Output'\n");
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
