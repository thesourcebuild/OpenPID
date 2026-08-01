/**
 * @file light_regulator.ino
 * @brief OpenPID Arduino sketch for a real LED and LDR light feedback loop.
 *
 * The PID holds the light level measured by an LDR at the configured setpoint
 * by adjusting LED PWM brightness. Wire the LDR voltage divider as
 * 5V -> LDR -> A0 -> 10k resistor -> GND for direct action. If the divider is
 * reversed, configure PID_REVERSE.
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

/** @brief LDR analog input pin. */
#define LDR_PIN (0)

/** @brief PWM-capable LED output pin. */
#define LED_PIN (3)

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

static pid_float_t Kp = 2.5f;
static pid_float_t Ki = 6.0f;
static pid_float_t Kd = 0.3f;

static PID_struct_t myPID;

static const unsigned long SampleTimeMs = 10UL;
static const pid_float_t dt = (pid_float_t)SampleTimeMs / 1000.0f;
static unsigned long lastTime = 0UL;

/*=======================================================================================
 * Private Function Prototypes
 *=======================================================================================*/

static void printPlotterSample(void);

/*=======================================================================================
 * Public Functions
 *=======================================================================================*/

void setup()
{
    Serial.begin(115200);

    Setpoint = 500.0f;

    pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, dt, 0.0f, 255.0f);
    /* Uncomment this if the LDR divider is wired so light makes analogRead() go down. */
    /* pid_set_direction(&myPID, PID_REVERSE); */

    pid_set_derivative_filter(&myPID, 0.4f);
    pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

    pinMode(LED_BUILTIN, OUTPUT);
    lastTime = millis();

    printPlotterSample();
}

void loop()
{
    unsigned long now = millis();

    if ((now - lastTime) >= SampleTimeMs)
    {
        Input = analogRead(LDR_PIN);
        Output = pid_update(&myPID);
        analogWrite(LED_PIN, (int)Output);
        lastTime = now;
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));

        printPlotterSample();
    }
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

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
