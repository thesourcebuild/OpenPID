/**
 * @file basic.ino
 * @brief Basic OpenPID Arduino sketch using analog input and PWM output.
 *
 * Reads analog input A0, drives PWM pin 3, and updates the PID controller at a
 * fixed 100 ms interval from the Arduino main loop scheduler.
 *
 * @copyright Copyright (c) 2026 Muhammad Hassaan Shah. All rights reserved.
 */

/*=======================================================================================
 * Includes
 *=======================================================================================*/

#include <open_pid.h>

/*=======================================================================================
 * Private Defines
 *=======================================================================================*/

/** @brief Analog input pin connected to the process measurement. */
#define PIN_INPUT (0)

/** @brief PWM output pin driven by the PID output. */
#define PIN_PWM_OUTPUT (3)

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

static pid_float_t Setpoint = 0.0f;
static pid_float_t Input = 0.0f;
static pid_float_t Output = 0.0f;

static pid_float_t Kp = 2.0f;
static pid_float_t Ki = 5.0f;
static pid_float_t Kd = 1.0f;

static PID_struct_t myPID;

static const unsigned long SampleTimeMs = 100UL;
static const pid_float_t dt = (pid_float_t)SampleTimeMs / 1000.0f;
static unsigned long lastTime = 0UL;

/*=======================================================================================
 * Private Function Prototypes
 *=======================================================================================*/

/* No private function prototypes. */

/*=======================================================================================
 * Public Functions
 *=======================================================================================*/

void setup()
{
    Input = analogRead(PIN_INPUT);
    Setpoint = 100.0f;

    pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, dt, 0.0f, 255.0f);
    pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

    pinMode(LED_BUILTIN, OUTPUT);
    lastTime = millis();
}

void loop()
{
    unsigned long now = millis();

    if ((now - lastTime) >= SampleTimeMs)
    {
        Input = analogRead(PIN_INPUT);
        Output = pid_update(&myPID);
        analogWrite(PIN_PWM_OUTPUT, (int)Output);
        lastTime = now;
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    }
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/* No private functions. */

/*################################### END OF FILE ######################################*/
