/**
 * @file rc.ino
 * @brief OpenPID Arduino sketch for a first-order RC plant.
 *
 * Set PID_RC_SIMULATION to 1 for a software RC plant, or 0 for a real RC
 * circuit where PWM pin 3 drives the RC node and A0 reads it.
 *
 * --- RC parameters ---
 * R = 30000 ohm, C = 10.0 uF, tau ~300 ms, dt/tau ~0.33.
 * Setpoint steps from 0 to 500 at sample 20 (controlled by SIMULATE_TEXTBOOK_STEP_SETPOINT).
 *
 * The software model converts PID output to voltage, applies exact RC
 * exponential charge and discharge behavior. The simulated feedback is quantized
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

#ifndef PID_RC_SIMULATION
/** @brief Select software RC simulation instead of real RC hardware. */
#define PID_RC_SIMULATION (1)
#endif

/** @brief Set to 1 for a delayed step from 0 to TARGETED_STEPPOINT at STEPPOINT_STEP_INDEX.
 *  Leave at 0 for an immediate setpoint at TARGETED_STEPPOINT.
 */
#define SIMULATE_TEXTBOOK_STEP_SETPOINT (1)

#if (SIMULATE_TEXTBOOK_STEP_SETPOINT)
/** @brief Sample index where the setpoint steps from 0 to TARGETED_STEPPOINT. */
#define STEPPOINT_STEP_INDEX (20UL)
#endif

#if (PID_RC_SIMULATION == 0)
/** @brief Real RC plant input pin. */
#define PIN_INPUT (A0)

/** @brief Real RC plant PWM output pin. */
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

#if (PID_RC_SIMULATION == 1)
static const pid_float_t R_OHMS = 30e3f;
static const pid_float_t C_FARADS = 10e-6f;
static const pid_float_t TAU = R_OHMS * C_FARADS;
static pid_float_t Input_v = 0.0f;
#endif

static const unsigned long SampleTimeMs = 100UL;
static const pid_float_t dt = (pid_float_t)SampleTimeMs / 1000.0f;
static const pid_float_t PWM_TO_V = 5.0f / 255.0f;
static const pid_float_t ADC_PER_VOLT = 1023.0f / 5.0f;
static const pid_float_t TARGETED_STEPPOINT = 500.0f;

static pid_float_t Setpoint =
#if (SIMULATE_TEXTBOOK_STEP_SETPOINT)
    0.0f;
#else
    TARGETED_STEPPOINT;
#endif
static pid_float_t Input = 0.0f;
static pid_float_t Output = 0.0f;

pid_float_t Kp = 0.4f;
pid_float_t Ki = 0.6f;
pid_float_t Kd = 0.0f;

static PID_struct_t myPID;
static unsigned long lastTime = 0UL;
static unsigned long sampleIndex = 0UL;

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

  pid_init(&myPID, &Setpoint, &Input, &Output, Kp, Ki, Kd, dt, 0.0f, 255.0f);
  pid_set_derivative_filter(&myPID, 0.4f);
  pid_set_mode(&myPID, PID_MODE_AUTOMATIC, 0.0f);

#if (PID_RC_SIMULATION == 0)
  pinMode(PIN_OUTPUT, OUTPUT);
  Input = analogRead(PIN_INPUT);
#endif

  pinMode(LED_BUILTIN, OUTPUT);

  Output = pid_update(&myPID);
#if (PID_RC_SIMULATION == 1)
  stepPlant();
#else
  analogWrite(PIN_OUTPUT, (int)Output);
#endif
  printPlotterSample();
  sampleIndex = 1UL;
}

void loop()
{
  unsigned long now = millis();

  if ((now - lastTime) >= SampleTimeMs)
  {
    if (SIMULATE_TEXTBOOK_STEP_SETPOINT && sampleIndex == STEPPOINT_STEP_INDEX)
    {
      Setpoint = TARGETED_STEPPOINT;
    }

#if (PID_RC_SIMULATION == 0)
    Input = analogRead(PIN_INPUT);
#endif
    Output = pid_update(&myPID);
#if (PID_RC_SIMULATION == 1)
    stepPlant();
#else
    analogWrite(PIN_OUTPUT, (int)Output);
#endif

    lastTime = now;
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));

    printPlotterSample();
    sampleIndex++;
  }
}

/*=======================================================================================
 * Private Functions
 *=======================================================================================*/

/**
 * @brief Advance the simulated RC plant by one PID sample.
 */
static void stepPlant(void)
{
#if (PID_RC_SIMULATION == 1)
  pid_float_t target_v = (pid_float_t)Output * PWM_TO_V;
  Input_v += (target_v - Input_v) * (1.0f - exp(-dt / TAU));

  Input = round(Input_v * ADC_PER_VOLT);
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
