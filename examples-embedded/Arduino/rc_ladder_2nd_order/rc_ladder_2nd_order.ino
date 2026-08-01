/**
 * @file rc_ladder_2nd_order.ino
 * @brief OpenPID Arduino sketch for a second-order RC ladder plant.
 *
 * Use PWM on pin 3 to drive the ladder and read the final node on A0.
 * The default build uses a software plant model so the sketch can run without
 * external hardware; define PID_RC_LADDER_SIMULATION as 0 to drive a real RC
 * ladder circuit matching the schematic. The simulated feedback is quantized
 * to 10-bit ADC resolution so it stays close to hardware behavior.
 * The default setpoint steps from 0 to 70 at sample 20; set
 * SIMULATE_TEXTBOOK_STEP_SETPOINT to 0 for an immediate 70 setpoint.
 *
 * @copyright Copyright (c) 2026 Muhammad Hassaan Shah. All rights reserved.
 */

/*=======================================================================================
 * Includes
 *=======================================================================================*/

#include <math.h>
#include <open_pid.h>

/*=======================================================================================
 * Private Defines
 *=======================================================================================*/

#ifndef PID_RC_LADDER_SIMULATION
/** @brief Select software RC ladder simulation instead of real RC hardware. */
#define PID_RC_LADDER_SIMULATION (1)
#endif

/** @brief Set to 1 for a delayed step from 0 to TARGETED_STEPPOINT at STEPPOINT_STEP_INDEX.
 *  Leave at 0 for an immediate setpoint at TARGETED_STEPPOINT.
 */
#define SIMULATE_TEXTBOOK_STEP_SETPOINT (1)

#if (SIMULATE_TEXTBOOK_STEP_SETPOINT)
/** @brief Sample index where the setpoint steps from 0 to TARGETED_STEPPOINT. */
#define STEPPOINT_STEP_INDEX (20UL)
#endif

#ifndef PID_RC_LADDER_PRINT_OUTPUT
/** @brief Set to 1 to also plot controller output on Arduino Serial Plotter. */
#define PID_RC_LADDER_PRINT_OUTPUT (1)
#endif

/** @brief PID sample time in milliseconds. */
#define SAMPLE_TIME_MS (100UL)

/** @brief Target setpoint value (unit: percent 0-100). */
#define TARGETED_STEPPOINT (70.0f)

/** @brief PWM output pin. */
#define PIN_OUTPUT (3)

/** @brief Analog feedback pin. */
#define PIN_INPUT (A0)

/*=======================================================================================
 * Private Variables
 *=======================================================================================*/

static pid_float_t Setpoint =
#if (SIMULATE_TEXTBOOK_STEP_SETPOINT)
    0.0f;
#else
    TARGETED_STEPPOINT;
#endif
static pid_float_t Input = 0.0f;
static pid_float_t Output = 0.0f;

static pid_float_t Kp = 0.8f;
static pid_float_t Ki = 12.0f;
static pid_float_t Kd = 0.0f;

static PID_struct_t myPID;

static const pid_float_t dt = (pid_float_t)SAMPLE_TIME_MS / 1000.0f;
static unsigned long lastTime = 0UL;

#if (SIMULATE_TEXTBOOK_STEP_SETPOINT)
/**
 * @brief Sample counter for the delayed setpoint step.
 * Not used when SIMULATE_TEXTBOOK_STEP_SETPOINT is undefined.
 */
static unsigned long sampleIndex = 0UL;
#endif

#if (PID_RC_LADDER_SIMULATION == 1)
static const pid_float_t R1_OHMS = 4700.0f;
static const pid_float_t R2_OHMS = 4700.0f; /* dominant tau ~270 ms, dt/tau ~0.37 */
static const pid_float_t C1_FARADS = 22e-6f;
static const pid_float_t C2_FARADS = 22e-6f;
static const pid_float_t PWM_TO_V = 5.0f / 255.0f;
static const pid_float_t VOLTS_TO_PCT = 100.0f / 5.0f;
static pid_float_t V1 = 0.0f;
static pid_float_t V2 = 0.0f;
#endif

/*=======================================================================================
 * Private Function Prototypes
 *=======================================================================================*/

static void stepPlant(void);
static void printPlotterSample(void);

/*=======================================================================================
 * Public Functions
 *=======================================================================================*/

void setup()
{
    Serial.begin(115200);

    pinMode(LED_BUILTIN, OUTPUT);

#if (PID_RC_LADDER_SIMULATION == 0)
    pinMode(PIN_OUTPUT, OUTPUT);
    Input = analogRead(PIN_INPUT) * 100.0f / 1023.0f;
#endif

    pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, dt, 0.0f, 255.0f);
    pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

    lastTime = millis();

    Output = pid_update(&myPID);
#if (PID_RC_LADDER_SIMULATION == 1)
    stepPlant();
#else
    analogWrite(PIN_OUTPUT, (int)Output);
#endif
    printPlotterSample();
}

void loop()
{
    unsigned long now = millis();

    if ((now - lastTime) >= SAMPLE_TIME_MS)
    {
#if (SIMULATE_TEXTBOOK_STEP_SETPOINT)
        if (sampleIndex == STEPPOINT_STEP_INDEX)
        {
            Setpoint = TARGETED_STEPPOINT;
        }
#endif
#if (PID_RC_LADDER_SIMULATION == 0)
        Input = analogRead(PIN_INPUT) * 100.0f / 1023.0f;
#endif
        Output = pid_update(&myPID);
#if (PID_RC_LADDER_SIMULATION == 1)
        stepPlant();
#else
        analogWrite(PIN_OUTPUT, (int)Output);
#endif

        lastTime = now;
#if (SIMULATE_TEXTBOOK_STEP_SETPOINT)
        sampleIndex++;
#endif
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));

        printPlotterSample();
    }
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/**
 * @brief Advance the simulated RC ladder by one PID sample.
 */
static void stepPlant(void)
{
#if (PID_RC_LADDER_SIMULATION == 1)
    const int substeps = 100;
    const pid_float_t sub_dt = dt / (pid_float_t)substeps;
    pid_float_t Vin = (pid_float_t)Output * PWM_TO_V;

    for (int i = 0; i < substeps; i++)
    {
        pid_float_t dV1 = (((Vin - V1) / R1_OHMS) - ((V1 - V2) / R2_OHMS)) / C1_FARADS;
        pid_float_t dV2 = ((V1 - V2) / R2_OHMS) / C2_FARADS;

        V1 += dV1 * sub_dt;
        V2 += dV2 * sub_dt;
    }

    Input = roundf(V2 * VOLTS_TO_PCT * 1023.0f / 100.0f) * 100.0f / 1023.0f;
#endif
}

/**
 * @brief Print one tab-separated sample for the Arduino Serial Plotter.
 */
static void printPlotterSample(void)
{
    Serial.print("Setpoint:");
    Serial.print(Setpoint);
    Serial.print('\t');
    Serial.print("Input:");
    Serial.print(Input);
#if (PID_RC_LADDER_PRINT_OUTPUT == 1)
    Serial.print('\t');
#if (SIMULATE_TEXTBOOK_STEP_SETPOINT == 1)
    Serial.print("OutputPct:");
    Serial.println((Output * 100.0f) / 255.0f);
#else
    Serial.print("Output:");
    Serial.println(Output);
#endif
#else
    Serial.println();
#endif
}

/*################################### END OF FILE ######################################*/
