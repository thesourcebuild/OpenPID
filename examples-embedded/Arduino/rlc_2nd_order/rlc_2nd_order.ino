/**
 * @file rlc_2nd_order.ino
 * @brief OpenPID Arduino sketch for a second-order RLC plant.
 *
 * Set PID_RLC_SIMULATION to 1 for a software RLC plant, or 0 for real hardware.
 * The simulated plant sub-steps the RLC differential equations at 1 ms for
 * numerical stability while the PID controller runs every 100 ms.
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

#ifndef PID_RLC_SIMULATION
/** @brief Select software RLC simulation instead of real RLC hardware. */
#define PID_RLC_SIMULATION (1)
#endif

#if (PID_RLC_SIMULATION == 0)
/** @brief Real RLC plant input pin. */
#define PIN_INPUT (A0)

/** @brief Real RLC plant PWM output pin. */
#define PIN_OUTPUT (3)
#endif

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

static const pid_float_t R_OHMS = 1000.0f;
static const pid_float_t L_HENRIES = 200.0f;
static const pid_float_t C_FARADS = 0.000470f;

static const unsigned long SampleTimeMs = 100UL;
static const pid_float_t dt = (pid_float_t)SampleTimeMs / 1000.0f;
static const pid_float_t SUB_DT = 0.001f;
static const int SUBSTEPS = (int)SampleTimeMs;
static const pid_float_t PWM_TO_V = 5.0f / 255.0f;
static const pid_float_t ADC_PER_VOLT = 1023.0f / 5.0f;

static pid_float_t Setpoint = 0.0f;
static pid_float_t Input = 0.0f;
static pid_float_t Output = 0.0f;

#if (PID_RLC_SIMULATION == 1)
static pid_float_t Vc = 0.0f;
static pid_float_t I_L = 0.0f;
#endif

static pid_float_t Kp = 0.5f;
static pid_float_t Ki = 1.0f;
static pid_float_t Kd = 0.3f;

static PID_struct_t myPID;
static unsigned long lastTime = 0UL;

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

    Setpoint = 500.0f;

    pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, dt, 0.0f, 255.0f);
    pid_set_derivative_filter(&myPID, 0.4f);
    pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

#if (PID_RLC_SIMULATION == 0)
    pinMode(PIN_OUTPUT, OUTPUT);
    Input = analogRead(PIN_INPUT);
#else
    randomSeed(12345);
#endif

    pinMode(LED_BUILTIN, OUTPUT);

    Output = pid_update(&myPID);
#if (PID_RLC_SIMULATION == 1)
    stepPlant();
#else
    analogWrite(PIN_OUTPUT, (int)Output);
#endif
    printPlotterSample();
}

void loop()
{
    unsigned long now = millis();

    if ((now - lastTime) >= SampleTimeMs)
    {
#if (PID_RLC_SIMULATION == 0)
        Input = analogRead(PIN_INPUT);
#endif
        Output = pid_update(&myPID);
#if (PID_RLC_SIMULATION == 1)
        stepPlant();
#else
        analogWrite(PIN_OUTPUT, (int)Output);
#endif

        lastTime = now;
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));

        printPlotterSample();
    }
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/**
 * @brief Advance the simulated RLC plant by one PID sample.
 */
static void stepPlant(void)
{
#if (PID_RLC_SIMULATION == 1)
    pid_float_t Vin = (pid_float_t)Output * PWM_TO_V;

    for (int j = 0; j < SUBSTEPS; j++)
    {
        I_L += ((Vin - Vc - R_OHMS * I_L) / L_HENRIES) * SUB_DT;
        Vc += (I_L / C_FARADS) * SUB_DT;
    }

    pid_float_t noise = (pid_float_t)(random(0, 21) - 10);
    Input = Vc * ADC_PER_VOLT + noise;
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
    Serial.print('\t');
    Serial.print("Output:");
    Serial.println(Output);
}

/*################################### END OF FILE ######################################*/
