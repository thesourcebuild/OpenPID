/**
 * @file adaptive_tunings.c
 * @brief Pure-C OpenPID adaptive tuning simulation example.
 *
 * Mirrors examples-embedded/Arduino/adaptive_tunings/adaptive_tunings.ino by switching
 * between conservative and aggressive tunings based on distance from setpoint.
 * A simulated first-order plant replaces Arduino I/O, and gnuplot displays the
 * controller response and active tuning mode.
 *
 * Build and run from the repository root:
 *   gcc -std=c99 -Wall -Wextra -o examples-gnuplot/adaptive_tunings.exe
 * src/open_pid.c examples-gnuplot/adaptive_tunings.c
 *   examples-gnuplot/adaptive_tunings.exe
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
  pid_float_t aggKp = 4.0f;
  pid_float_t aggKi = 0.2f;
  pid_float_t aggKd = 1.0f;
  pid_float_t consKp = 1.0f;
  pid_float_t consKi = 0.05f;
  pid_float_t consKd = 0.25f;
  pid_float_t Setpoint = 100.0f;
  pid_float_t Input = 0.0f;
  pid_float_t Output = 0.0f;

  PID_struct_t myPID;
  pid_init(&myPID, &Setpoint, &Input, &Output, consKp, consKi, consKd, 0.1f,
           0.0f, 255.0f);
  pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);
  const pid_float_t plant_gain = 0.05f;

  pid_float_t t[NUM_STEPS];
  pid_float_t setpoint_h[NUM_STEPS];
  pid_float_t input_h[NUM_STEPS];
  pid_float_t output_h[NUM_STEPS];
  pid_float_t mode_h[NUM_STEPS];

  for (int i = 0; i < NUM_STEPS; i++)
  {
    pid_float_t gap = fabsf(Setpoint - Input);
    if (gap < 10.0f)
    {
      pid_set_tunings(&myPID, consKp, consKi, consKd);
    }
    else
    {
      pid_set_tunings(&myPID, aggKp, aggKi, aggKd);
    }

    Output = pid_update(&myPID);
    Input += (Output - Input) * plant_gain;

    t[i] = (pid_float_t)i;
    setpoint_h[i] = Setpoint;
    input_h[i] = Input;
    output_h[i] = Output;
    mode_h[i] = (gap < 10.0f) ? 0.0f : 100.0f;

    printf("step %3d  %-12s Output=%7.3f  Input=%7.3f\n", i,
           (gap < 10.0f) ? "conservative" : "aggressive", Output, Input);
  }

  FILE *gp = gnuplot_open("PID_AdaptiveTunings");
  if (!gp)
  {
    return 1;
  }

  fprintf(gp, "set y2label 'mode'\n");
  fprintf(gp, "set y2tics\n");
  fprintf(gp, "set y2range [-10:110]\n");
  fprintf(gp, "set ytics nomirror\n");

  fprintf(gp, "plot '-' with lines lw 2 title 'Setpoint', "
              "'-' with lines lw 2 title 'Input', "
              "'-' with lines lw 1 dt 2 title 'Output', "
              "'-' with steps lw 1.5 lc rgb '#d62728' axes x1y2 title "
              "'Aggressive (100) / Conservative (0)'\n");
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
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], mode_h[i]);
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
