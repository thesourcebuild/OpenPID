/**
 * @file p_on_measurement.c
 * @brief Pure-C OpenPID proportional-on-measurement comparison example.
 *
 * Runs three controllers against matching first-order plants: default
 * proportional-on-error behavior, proportional-on-measurement, and a weighted
 * blend of both. The gnuplot output makes the setpoint-response tradeoff
 * visible.
 *
 * Build and run from the repository root:
 *   gcc -std=c99 -Wall -Wextra -o examples-gnuplot/p_on_measurement.exe src/open_pid.c
 * examples-gnuplot/p_on_measurement.c examples-gnuplot/p_on_measurement.exe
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

static pid_float_t stepPlant(PID_struct_t *pid, pid_float_t *input, pid_float_t plant_gain);

/*=======================================================================================
 * Public Functions
 *=======================================================================================*/

int main(void)
{
  const pid_float_t plant_gain = 0.05f;
  pid_float_t Setpoint = 100.0f;
  pid_float_t InputError = 0.0f;
  pid_float_t InputMeasurement = 0.0f;
  pid_float_t InputWeighted = 0.0f;
  pid_float_t OutputError = 0.0f;
  pid_float_t OutputMeasurement = 0.0f;
  pid_float_t OutputWeighted = 0.0f;

  PID_struct_t pidError;
  PID_struct_t pidMeasurement;
  PID_struct_t pidWeighted;

  pid_init(&pidError, &Setpoint, &InputError, &OutputError, 2.0f, 5.0f, 1.0f,
           0.1f, 0.0f, 255.0f);
  pid_set_mode(&pidError, PID_MODE_AUTOMATIC, 0.0f);

  pid_init(&pidMeasurement, &Setpoint, &InputMeasurement, &OutputMeasurement,
           2.0f, 5.0f, 1.0f, 0.1f, 0.0f, 255.0f);
  pid_set_proportional_mode(&pidMeasurement, PID_P_ON_MEASUREMENT);
  pid_set_mode(&pidMeasurement, PID_MODE_AUTOMATIC, 0.0f);

  pid_init(&pidWeighted, &Setpoint, &InputWeighted, &OutputWeighted, 2.0f, 5.0f,
           1.0f, 0.1f, 0.0f, 255.0f);
  pid_set_setpoint_weight(&pidWeighted, 0.5f);
  pid_set_mode(&pidWeighted, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t t[NUM_STEPS];
  pid_float_t setpoint_h[NUM_STEPS];
  pid_float_t inputError_h[NUM_STEPS];
  pid_float_t inputMeasurement_h[NUM_STEPS];
  pid_float_t inputWeighted_h[NUM_STEPS];
  pid_float_t outputError_h[NUM_STEPS];
  pid_float_t outputMeasurement_h[NUM_STEPS];
  pid_float_t outputWeighted_h[NUM_STEPS];

  for (int i = 0; i < NUM_STEPS; i++)
  {
    pid_float_t outE = stepPlant(&pidError, &InputError, plant_gain);
    pid_float_t outM = stepPlant(&pidMeasurement, &InputMeasurement, plant_gain);
    pid_float_t outW = stepPlant(&pidWeighted, &InputWeighted, plant_gain);

    t[i] = (pid_float_t)i;
    setpoint_h[i] = Setpoint;
    inputError_h[i] = InputError;
    inputMeasurement_h[i] = InputMeasurement;
    inputWeighted_h[i] = InputWeighted;
    outputError_h[i] = outE;
    outputMeasurement_h[i] = outM;
    outputWeighted_h[i] = outW;

    printf("step %3d  P_ON_ERROR: Output=%7.3f Input=%7.3f | "
           "P_ON_MEASUREMENT: Output=%7.3f Input=%7.3f | "
           "P_ON_WEIGHTED(0.5): Output=%7.3f Input=%7.3f\n",
           i, outE, InputError, outM, InputMeasurement, outW, InputWeighted);
  }

  FILE *gp = gnuplot_open(
      "PID_p_on_measurement: Proportional-on-Error vs Measurement vs Weighted");
  if (!gp)
  {
    return 1;
  }

  fprintf(gp, "plot '-' with lines lw 2 title 'Setpoint', "
              "'-' with lines lw 2 title 'Input (error mode)', "
              "'-' with lines lw 2 title 'Input (measurement mode)', "
              "'-' with lines lw 2 title 'Input (weighted 0.5)', "
              "'-' with lines lw 1 dt 2 title 'Output (error mode)', "
              "'-' with lines lw 1 dt 2 title 'Output (measurement mode)', "
              "'-' with lines lw 1 dt 2 title 'Output (weighted 0.5)'\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], setpoint_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], inputError_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], inputMeasurement_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], inputWeighted_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], outputError_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], outputMeasurement_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_STEPS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], outputWeighted_h[i]);
  }
  fprintf(gp, "e\n");

  fflush(gp);
  GNUPLOT_PCLOSE(gp);
  return 0;
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/**
 * @brief Run one PID step and first-order plant update.
 *
 * @param[in,out] pid Controller instance.
 * @param[in,out] input Current plant input/output state.
 * @param[in] plant_gain First-order plant response gain per sample.
 *
 * @return Controller output for the current step.
 */
static pid_float_t stepPlant(PID_struct_t *pid, pid_float_t *input, pid_float_t plant_gain)
{
  pid_float_t output = pid_update(pid);
  *input += (output - *input) * plant_gain;
  return output;
}

/*################################### END OF FILE
 * ######################################*/
