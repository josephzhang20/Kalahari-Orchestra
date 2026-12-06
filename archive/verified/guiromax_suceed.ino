
/*
 * Kalahari Orchestra V2.0
 * Hardware Integration Test
 *
 * 1. Press any of the 9 buttons to activate the Guiro motor.
 * 2. Release all buttons to stop the motor.
 * 3. Rotate the BPM potentiometer to control the 8 step LEDs.
 */

// ---------- Pin Assignment ----------

const int buttonPins[9] = {
  2, 3, 4, 5, 6, 7, 8, 9, 10
};

const int ledPins[8] = {
  41, 42, 43, 44, 45, 46, 47, 48
};

const int BPM_PIN = A0;

const int MOTOR_IN1 = 11;
const int MOTOR_IN2 = 25;

const int MOTOR_SPEED = 255;

// ---------- Setup ----------

void setup() {

  // Initialise buttons
  for (int i = 0; i < 9; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  // Initialise LEDs
  for (int i = 0; i < 8; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }

  // Initialise potentiometer
  pinMode(BPM_PIN, INPUT);

  // Initialise motor
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);

  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
}

// ---------- Main Loop ----------

void loop() {

  testButtonsAndMotor();
  testPotentiometerAndLEDs();

  delay(5);
}

// ---------- Button and Motor Test ----------

void testButtonsAndMotor() {

  bool anyButtonPressed = false;

  for (int i = 0; i < 9; i++) {

    if (digitalRead(buttonPins[i]) == LOW) {
      anyButtonPressed = true;
      break;
    }
  }

  if (anyButtonPressed) {
    analogWrite(MOTOR_IN1, MOTOR_SPEED);
    digitalWrite(MOTOR_IN2, LOW);
  }
  else {
    analogWrite(MOTOR_IN1, 0);
    digitalWrite(MOTOR_IN2, LOW);
  }
}

// ---------- Potentiometer and LED Test ----------

void testPotentiometerAndLEDs() {

  int potValue = analogRead(BPM_PIN);

  // Convert potentiometer reading to 0-8 LEDs
  int ledCount = (potValue * 9L) / 1024;

  for (int i = 0; i < 8; i++) {

    if (i < ledCount) {
      digitalWrite(ledPins[i], HIGH);
    }
    else {
      digitalWrite(ledPins[i], LOW);
    }
  }
}
