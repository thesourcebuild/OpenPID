/**
 * @file relay_output.c
 * @brief Pure-C OpenPID relay time-proportioning simulation example.
 *
 * Mirrors examples-embedded/Arduino/relay_output/relay_output.ino with a simulated
 * heater and temperature plant. The PID output represents relay on-time inside
 * a fixed time-proportioning window.
 *
 * Build and run from the repository root:
 *   gcc -std=c99 -Wall -Wextra -o examples-gnuplot/relay_output.exe
 * src/open_pid.c examples-gnuplot/relay_output.c examples-gnuplot/relay_output.exe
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

/** @brief Simulation tick period in milliseconds. */
#define TICK_MS (50.0f)

/** @brief PID sample period in milliseconds. */
#define SAMPLE_MS (100.0f)

/** @brief Relay time-proportioning window size in milliseconds. */
#define WINDOW_MS (5000.0f)

/** @brief Number of simulated ticks. */
#define NUM_TICKS (600)

/** @brief Minimum relay dwell time in milliseconds. */
#define MIN_DWELL_MS (200.0f)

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
  pid_float_t Input = 20.0f;
  pid_float_t Output = 0.0f;
  PID_struct_t myPID;

  pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, SAMPLE_MS / 1000.0f,
           0.0f, WINDOW_MS);
  pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

  pid_float_t windowStartMs = 0.0f;
  pid_float_t sampleAccumMs = 0.0f;
  pid_float_t simTimeMs = 0.0f;
  int relay_on = 0;
  pid_float_t lastSwitchMs = -MIN_DWELL_MS;

  const pid_float_t heat_gain = 2.0f;
  const pid_float_t cool_loss = 0.01f;

  pid_float_t t[NUM_TICKS];
  pid_float_t setpoint_h[NUM_TICKS];
  pid_float_t input_h[NUM_TICKS];
  pid_float_t duty_h[NUM_TICKS];
  pid_float_t relay_h[NUM_TICKS];

  for (int i = 0; i < NUM_TICKS; i++)
  {
    sampleAccumMs += TICK_MS;
    if (sampleAccumMs >= SAMPLE_MS)
    {
      Output = pid_update(&myPID);
      sampleAccumMs = 0.0f;
    }

    if ((simTimeMs - windowStartMs) > WINDOW_MS)
    {
      windowStartMs += WINDOW_MS;
    }

    int desired_relay_on = ((simTimeMs - windowStartMs) < Output) ? 1 : 0;
    if (desired_relay_on != relay_on &&
        (simTimeMs - lastSwitchMs) >= MIN_DWELL_MS)
    {
      relay_on = desired_relay_on;
      lastSwitchMs = simTimeMs;
    }

    pid_float_t heater_power = relay_on ? heat_gain : 0.0f;
    Input += heater_power - Input * cool_loss;

    simTimeMs += TICK_MS;

    t[i] = simTimeMs / 1000.0f;
    setpoint_h[i] = Setpoint;
    input_h[i] = Input;
    duty_h[i] = Output / WINDOW_MS * 100.0f;
    relay_h[i] = relay_on ? 100.0f : 0.0f;

    printf("t=%6.2fs  relay=%s  duty=%5.1f%%  Input=%7.3f\n", t[i],
           relay_on ? "ON " : "OFF", duty_h[i], Input);
  }

  FILE *gp = gnuplot_open("PID_RelayOutput");
  if (!gp)
  {
    return 1;
  }

  fprintf(gp, "set xlabel 'time (s)'\n");
  fprintf(gp, "set ylabel 'temperature'\n");
  fprintf(gp, "set y2label 'duty / relay (%%)'\n");
  fprintf(gp, "set y2tics\n");
  fprintf(gp, "set y2range [-10:110]\n");
  fprintf(gp, "set ytics nomirror\n");

  fprintf(gp, "plot '-' with lines lw 2 title 'Setpoint', "
              "'-' with lines lw 2 title 'Input', "
              "'-' with lines lw 1 dt 2 axes x1y2 title 'Duty cycle (%%)', "
              "'-' with steps lw 1.5 lc rgb '#d62728' axes x1y2 title 'Relay "
              "(on=100)'\n");
  for (int i = 0; i < NUM_TICKS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], setpoint_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_TICKS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], input_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_TICKS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], duty_h[i]);
  }
  fprintf(gp, "e\n");
  for (int i = 0; i < NUM_TICKS; i++)
  {
    fprintf(gp, "%f %f\n", t[i], relay_h[i]);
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
