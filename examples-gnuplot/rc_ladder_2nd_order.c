/**
 * @file rc_ladder_2nd_order.c
 * @brief Pure-C OpenPID second-order RC ladder simulation example.
 *
 * Simulates a PID controller driving a two-section RC ladder low-pass plant.
 * The plant has two energy-storage elements, so the closed-loop plant is
 * second order. The measured output is quantized to 10-bit ADC resolution so
 * the software trace matches the Proteus hardware behavior closely. The
 * dominant time constant is about 270 ms to match the Arduino example.
 * default build steps the setpoint from 0 to 70 at sample 20.
 *
 * Build and run from the repository root:
 *   gcc -std=c99 -Wall -Wextra -o examples-gnuplot/rc_ladder_2nd_order.exe
 * src/open_pid.c examples-gnuplot/rc_ladder_2nd_order.c -lm
 *   examples-gnuplot/rc_ladder_2nd_order.exe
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
#define NUM_STEPS (180)

/** @brief Set to 1 for a delayed step from 0 to STEP_TARGET at STEP_INDEX.
 *  Leave at 0 for an immediate setpoint at STEP_TARGET.
 */
#define STEP_SETPOINT (1)

#if (STEP_SETPOINT)
/** @brief Sample index where the setpoint steps from 0 to STEP_TARGET. */
#define STEP_INDEX (20)
#endif

/** @brief Target setpoint value (unit: percent 0-100). */
#define STEP_TARGET (70.0f)

/** @brief Local PI constant for portable C99 builds. */
#define PID_EXAMPLE_PI (3.14159265358979323846f)

/*=======================================================================================
 * Public Functions
 *=======================================================================================*/

int main(void)
{
    pid_float_t Kp = 0.8f;
    pid_float_t Ki = 12.0f;
    pid_float_t Kd = 0.0f;
#if (STEP_SETPOINT)
    pid_float_t Setpoint = 0.0f;
#else
    pid_float_t Setpoint = STEP_TARGET;
#endif
    pid_float_t V1 = 0.0f;
    pid_float_t V2 = 0.0f;
    pid_float_t Input = 0.0f;
    pid_float_t Output = 0.0f;
    PID_struct_t myPID;

    pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, 0.1f, 0.0f, 255.0f);
    pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

    const pid_float_t R1 = 4700.0f;
    const pid_float_t R2 = 4700.0f;
    const pid_float_t C1 = 22e-6f;
    const pid_float_t C2 = 22e-6f;
    const pid_float_t dt = 0.1f;

    const pid_float_t sub_dt = 0.001f;
    const int substeps = (int)(dt / sub_dt + 0.5f);

    const pid_float_t pwm_to_v = 5.0f / 255.0f;
    const pid_float_t volts_to_pct = 100.0f / 5.0f;

    pid_float_t t[NUM_STEPS];
    pid_float_t setpoint_h[NUM_STEPS];
    pid_float_t input_h[NUM_STEPS];
    pid_float_t output_h[NUM_STEPS];

    for (int i = 0; i < NUM_STEPS; i++)
    {
#if (STEP_SETPOINT)
        if (i == STEP_INDEX)
        {
            Setpoint = STEP_TARGET;
        }
#endif
        Output = pid_update(&myPID);
        pid_float_t Vin = Output * pwm_to_v;

        for (int j = 0; j < substeps; j++)
        {
            pid_float_t dV1 = (((Vin - V1) / R1) - ((V1 - V2) / R2)) / C1;
            pid_float_t dV2 = ((V1 - V2) / R2) / C2;

            V1 += dV1 * sub_dt;
            V2 += dV2 * sub_dt;
        }

        Input = roundf(V2 * volts_to_pct * 1023.0f / 100.0f) * 100.0f / 1023.0f;

        t[i] = (pid_float_t)i;
        setpoint_h[i] = Setpoint;
        input_h[i] = Input;
        output_h[i] = Output;

        printf("step %3d  Setpoint=%6.2f  Input=%6.2f  Output=%7.3f  V2=%.3f\n",
               i, Setpoint, Input, Output, V2);
    }

    FILE *gp = gnuplot_open("PID_RC_Ladder_2nd_Order");
    if (!gp)
    {
        return 1;
    }

    fprintf(gp, "set xrange [0:%d]\n", NUM_STEPS - 1);
    fprintf(gp, "set yrange [0:100]\n");
    fprintf(gp, "set ylabel 'Level (%%)'\n");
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

    printf("\n--- RC ladder parameters ---\n");
    printf("R1 = %.0f ohm, R2 = %.0f ohm, C1 = %.1f uF, C2 = %.1f uF\n",
           R1, R2, C1 * 1e6f, C2 * 1e6f);
    printf("Plant dominant time constant ~270 ms, dt/tau ~0.37, well within sampling guidelines.\n");
#if (STEP_SETPOINT)
    printf("Setpoint steps from 0 to %.0f at sample %d (controlled by STEP_SETPOINT).\n",
           (double)STEP_TARGET, STEP_INDEX);
#else
    printf("Setpoint is fixed at %.0f from the start (STEP_SETPOINT undefined).\n",
           (double)STEP_TARGET);
#endif

    return 0;
}

/*################################### END OF FILE ######################################*/
