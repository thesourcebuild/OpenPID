/**
 * @file relay_output.ino
 * @brief OpenPID Arduino sketch for relay time-proportioning output.
 *
 * Define PID_RELAY_OUTPUT_SIMULATION as 1 for a software heater/temperature
 * plant, or 0 to drive a real relay and read a real sensor.
 *
 * Converts the continuous PID output into relay on-time inside a fixed window,
 * which is a slow PWM-style control method for ON/OFF actuators.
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

#ifndef PID_RELAY_OUTPUT_SIMULATION
/** @brief Select software relay simulation instead of real relay hardware. */
#define PID_RELAY_OUTPUT_SIMULATION (1)
#endif

#if (PID_RELAY_OUTPUT_SIMULATION == 0)
/** @brief Analog input pin connected to the process measurement. */
#define PIN_INPUT (A0)

/** @brief Digital output pin controlling the relay. */
#define RELAY_PIN (6)
#endif

/** @brief Relay time-proportioning window size in milliseconds. */
#define WINDOW_SIZE_MS (5000UL)

/** @brief PID sample time in milliseconds. */
#define SAMPLE_TIME_MS (100UL)

/** @brief Relay simulation plant tick in milliseconds. */
#define TICK_TIME_MS (50UL)

/** @brief Minimum relay dwell time in milliseconds for the simulation model. */
#define MIN_DWELL_MS (200UL)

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
static unsigned long windowStartTime = 0UL;
static unsigned long lastTime = 0UL;
static unsigned long lastTickTime = 0UL;

#if (PID_RELAY_OUTPUT_SIMULATION == 1)
static int relayOn = 0;
static unsigned long lastSwitchTime = 0UL;
static const pid_float_t heat_gain = 2.0f;
static const pid_float_t cool_loss = 0.01f;
#endif

/*=======================================================================================
 * Private Function Prototypes
 *=======================================================================================*/

static void updateRelayWindow(void);
static void stepPlant(void);
static void printPlotterSample(void);

/*=======================================================================================
 * Public Functions
 *=======================================================================================*/

void setup()
{
    Serial.begin(115200);

    Setpoint = 100.0f;

#if (PID_RELAY_OUTPUT_SIMULATION == 0)
    pinMode(RELAY_PIN, OUTPUT);
    Input = analogRead(PIN_INPUT) * 100.0f / 1023.0f;
#else
    relayOn = 0;
    lastSwitchTime = millis() - MIN_DWELL_MS;
    Input = 20.0f;
#endif

    pinMode(LED_BUILTIN, OUTPUT);

    windowStartTime = millis();
    lastTime = millis();
    lastTickTime = millis();

    pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd,
             (pid_float_t)SAMPLE_TIME_MS / 1000.0f, 0.0f, (pid_float_t)WINDOW_SIZE_MS);
    pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

    Output = pid_update(&myPID);
    updateRelayWindow();
    printPlotterSample();
}

void loop()
{
    unsigned long now = millis();

    if ((now - lastTime) >= SAMPLE_TIME_MS)
    {
#if (PID_RELAY_OUTPUT_SIMULATION == 0)
        Input = analogRead(PIN_INPUT) * 100.0f / 1023.0f;
#endif
        Output = pid_update(&myPID);
        lastTime = now;
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));

        printPlotterSample();
    }

    updateRelayWindow();

#if (PID_RELAY_OUTPUT_SIMULATION == 1)
    while ((millis() - lastTickTime) >= TICK_TIME_MS)
    {
        stepPlant();
        lastTickTime += TICK_TIME_MS;
    }
#endif
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/**
 * @brief Drive the relay according to the current time-proportioning window.
 */
static void updateRelayWindow(void)
{
    unsigned long elapsed = millis() - windowStartTime;

    if (elapsed > WINDOW_SIZE_MS)
    {
        windowStartTime += WINDOW_SIZE_MS;
        elapsed = millis() - windowStartTime;
    }

#if (PID_RELAY_OUTPUT_SIMULATION == 0)
    digitalWrite(RELAY_PIN, (elapsed < (unsigned long)Output) ? HIGH : LOW);
#else
    int desiredRelayOn = (elapsed < (unsigned long)Output) ? 1 : 0;

    if ((desiredRelayOn != relayOn) && ((millis() - lastSwitchTime) >= MIN_DWELL_MS))
    {
        relayOn = desiredRelayOn;
        lastSwitchTime = millis();
    }
#endif
}

/**
 * @brief Advance the simulated heater/temperature plant by one tick.
 */
static void stepPlant(void)
{
#if (PID_RELAY_OUTPUT_SIMULATION == 1)
    pid_float_t heater_power = relayOn ? heat_gain : 0.0f;
    Input += heater_power - Input * cool_loss;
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
    Serial.print("Duty cycle (%):");
    Serial.print((Output * 100.0f) / (pid_float_t)WINDOW_SIZE_MS);
#if (PID_RELAY_OUTPUT_SIMULATION == 1)
    Serial.print('\t');
    Serial.print("Relay (on=100):");
    Serial.println(relayOn ? 100.0f : 0.0f);
#else
    Serial.println();
#endif
}

/*################################### END OF FILE ######################################*/
