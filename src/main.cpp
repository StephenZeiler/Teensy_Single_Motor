#include <Arduino.h>
#include <math.h>

// =====================
// PINS (Teensy 4.1)
// =====================
const int stepPin   = 2;   // STEP -> driver
const int dirPin    = 3;   // DIR  -> driver
const int enablePin = 4;   // ENA  -> driver (adjust active level if needed)

// Arduino -> Teensy trigger (HIGH = start move)
const int triggerPin = 5;  // connect Arduino output to this pin

// Optional Teensy -> Arduino "done" pulse (HIGH when finished)
const int donePin = 6;     // optional; can omit if you don't need it

// =====================
// MOVE PARAMETERS
// =====================
const int TOTAL_STEPS = 200;

// Keep these EXACT values/behavior
int MIN_STEP_DELAY = 31;
int MAX_STEP_DELAY = 616;
int ACCEL_STEPS    = 46;
int DECEL_STEPS    = 15;

// =====================
// MOTOR STATE
// =====================
unsigned long lastStepTime = 0;
int stepsTaken = 0;
bool isMoving = false;
bool stepHigh = false;

// Trigger edge detect
bool lastTriggerState = LOW;

// Optional done pulse settings
const unsigned long DONE_PULSE_US = 2000; // 2ms pulse
bool donePulsing = false;
unsigned long donePulseStart = 0;

void startMove()
{
  // Set direction / enable however you want (fixed direction shown)
  digitalWrite(enablePin, LOW);   // NOTE: change if your driver enable is active-high
  digitalWrite(dirPin, LOW);      // fixed direction; change if needed

  isMoving = true;
  stepHigh = false;
  stepsTaken = 0;
  lastStepTime = micros();
}

void finishMove(unsigned long currentTime)
{
  isMoving = false;
  stepsTaken = 0;
  stepHigh = false;

  // Ensure STEP is low when idle
  digitalWrite(stepPin, LOW);

  // Optional: pulse DONE high to Arduino
  digitalWrite(donePin, HIGH);
  donePulsing = true;
  donePulseStart = currentTime;
}

void stepMotor()
{
  unsigned long currentTime = micros();

  if (isMoving)
  {
    unsigned long stepDelay;

    // --- KEEP EXACT stepping math ---
    if (stepsTaken < ACCEL_STEPS)
    {
      float progress = (float)stepsTaken / ACCEL_STEPS;
      stepDelay =
        MAX_STEP_DELAY * pow((float)MIN_STEP_DELAY / MAX_STEP_DELAY, progress);
    }
    else
    {
      float progress =
        (float)(stepsTaken - ACCEL_STEPS) / DECEL_STEPS;
      stepDelay =
        MIN_STEP_DELAY * pow((float)MAX_STEP_DELAY / MIN_STEP_DELAY, progress);
    }

    stepDelay = constrain(stepDelay, MIN_STEP_DELAY, MAX_STEP_DELAY);
    // --- END KEEP EXACT ---

    if (currentTime - lastStepTime >= stepDelay)
    {
      if (!stepHigh)
      {
        digitalWrite(stepPin, HIGH);
        stepHigh = true;
      }
      else
      {
        digitalWrite(stepPin, LOW);
        stepHigh = false;
        stepsTaken++;

        if (stepsTaken >= TOTAL_STEPS)
        {
          finishMove(currentTime);
        }
      }
      lastStepTime = currentTime;
    }
  }

  // handle DONE pulse timing (non-blocking)
  if (donePulsing && (currentTime - donePulseStart >= DONE_PULSE_US))
  {
    digitalWrite(donePin, LOW);
    donePulsing = false;
  }
}

void setup()
{
  pinMode(stepPin, OUTPUT);
  pinMode(dirPin, OUTPUT);
  pinMode(enablePin, OUTPUT);

  pinMode(triggerPin, INPUT_PULLDOWN); // Teensy has pulldown available
  pinMode(donePin, OUTPUT);

  digitalWrite(stepPin, LOW);
  digitalWrite(dirPin, LOW);
  digitalWrite(donePin, LOW);

  // Disable or enable driver as desired while idle:
  digitalWrite(enablePin, LOW); // change if needed
}

void loop()
{
  // Detect rising edge from Arduino trigger
  bool trig = digitalRead(triggerPin);
  if (!isMoving && trig == HIGH && lastTriggerState == LOW)
  {
    startMove();
  }
  lastTriggerState = trig;

  // Run motor service as fast as possible
  stepMotor();
}
