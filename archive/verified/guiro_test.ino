
/*
 * Kalahari Orchestra
 * Guiro DC Motor - Functional Test
 * Arduino Mega 2560
 * Motor Driver: DRV8833
 */

// Button pins
const int buttonPins[] = {2, 3, 4, 5, 6, 7, 8, 9, 10};
const int numButtons = 9;

// Guiro DC motor pins
const int MOTOR_IN1 = 11;
const int MOTOR_IN2 = 25;

// Motor speed (0-255)
const int MOTOR_SPEED = 180;

void setup() {
  // Initialise all buttons
  for (int i = 0; i < numButtons; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  // Initialise motor driver
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);

  // Motor initially stopped
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
}

void loop() {
  bool anyButtonPressed = false;

  // Check all buttons
  for (int i = 0; i < numButtons; i++) {
    if (digitalRead(buttonPins[i]) == LOW) {
      anyButtonPressed = true;
      break;
    }
  }

  // Control the Guiro motor
  if (anyButtonPressed) {
    analogWrite(MOTOR_IN1, MOTOR_SPEED);
    digitalWrite(MOTOR_IN2, LOW);
  } else {
    analogWrite(MOTOR_IN1, 0);
    digitalWrite(MOTOR_IN2, LOW);
  }
}

