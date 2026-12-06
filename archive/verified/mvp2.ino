
/*
  Physical Computing - MVP 2
  4-Step Mechanical Sequencer + Step LEDs

  Arduino Mega 2560 R3

  Select: D22
  Steps:  D23, D24, D25, D26

  Step LEDs: D30, D31, D32, D33
  (Each LED has a 220-ohm series resistor)

  DRV8833 IN1: D5 via 220 ohms
  DRV8833 IN2: D6 via 220 ohms

  Buttons: INPUT_PULLUP (pressed = LOW)
*/

const byte SELECT_PIN = 22;
const byte STEP_PINS[4] = {23, 24, 25, 26};
const byte STEP_LED_PINS[4] = {30, 31, 32, 33};

const byte MOTOR_IN1 = 5;
const byte MOTOR_IN2 = 6;
const byte STATUS_LED = LED_BUILTIN;

// Timing
const unsigned long STEP_INTERVAL = 500;
const unsigned long MOTOR_PULSE = 200;
const unsigned long PLAYHEAD_FLASH = 120;
const unsigned long DEBOUNCE_TIME = 30;

const byte MOTOR_SPEED = 220;

enum Mode {
  WAITING,
  EDITING,
  PLAYING
};

Mode mode = WAITING;

bool steps[4] = {false, false, false, false};

byte currentStep = 0;
unsigned long stepStartTime = 0;
bool motorRunning = false;

// Button states
const byte ALL_BUTTON_PINS[5] = {
  SELECT_PIN, 23, 24, 25, 26
};

struct ButtonState {
  bool lastReading;
  bool stableState;
  unsigned long lastChange;
};

ButtonState buttons[5];

// Detect a new button press (with debounce)
bool buttonPressed(byte index, unsigned long now) {
  bool reading = digitalRead(ALL_BUTTON_PINS[index]);

  if (reading != buttons[index].lastReading) {
    buttons[index].lastReading = reading;
    buttons[index].lastChange = now;
  }

  if (now - buttons[index].lastChange >= DEBOUNCE_TIME) {
    if (reading != buttons[index].stableState) {
      buttons[index].stableState = reading;

      if (reading == LOW) {
        return true;
      }
    }
  }

  return false;
}

// Motor control
void setMotor(bool runMotor) {
  if (runMotor == motorRunning) {
    return;
  }

  motorRunning = runMotor;

  digitalWrite(MOTOR_IN2, LOW);

  if (runMotor) {
    analogWrite(MOTOR_IN1, MOTOR_SPEED);
  } else {
    analogWrite(MOTOR_IN1, 0);
  }
}

// Print pattern
void printPattern() {
  Serial.print("Pattern: ");

  for (byte i = 0; i < 4; i++) {
    Serial.print(steps[i] ? "1" : "0");
  }

  Serial.println();
}

// Select button controls the mode
void handleSelect(unsigned long now) {
  if (mode == WAITING) {
    mode = EDITING;
    Serial.println("MODE: EDITING");
    printPattern();
  }

  else if (mode == EDITING) {
    mode = PLAYING;
    currentStep = 0;
    stepStartTime = now;

    Serial.println("MODE: PLAYING");
    printPattern();
    Serial.println("Current step: 1");
  }

  else if (mode == PLAYING) {
    mode = EDITING;
    setMotor(false);

    Serial.println("MODE: STOPPED / EDITING");
  }
}

// Control all four new Step LEDs
void updateStepLEDs(unsigned long now) {

  for (byte i = 0; i < 4; i++) {
    bool ledOn = false;

    if (mode == EDITING) {
      // Show the selected pattern
      ledOn = steps[i];
    }

    else if (mode == PLAYING) {
      // Keep showing the pattern
      ledOn = steps[i];

      // Briefly invert the current Step LED
      // to show the playhead position.
      if (i == currentStep &&
          now - stepStartTime < PLAYHEAD_FLASH) {
        ledOn = !ledOn;
      }
    }

    digitalWrite(
      STEP_LED_PINS[i],
      ledOn ? HIGH : LOW
    );
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(STATUS_LED, OUTPUT);

  analogWrite(MOTOR_IN1, 0);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(STATUS_LED, LOW);

  // Configure all buttons
  for (byte i = 0; i < 5; i++) {
    pinMode(ALL_BUTTON_PINS[i], INPUT_PULLUP);

    bool initial = digitalRead(ALL_BUTTON_PINS[i]);

    buttons[i].lastReading = initial;
    buttons[i].stableState = initial;
    buttons[i].lastChange = millis();
  }

  // Configure all four Step LEDs
  for (byte i = 0; i < 4; i++) {
    pinMode(STEP_LED_PINS[i], OUTPUT);
    digitalWrite(STEP_LED_PINS[i], LOW);
  }

  Serial.println("=========================");
  Serial.println("4-Step Mechanical Sequencer");
  Serial.println("MVP 2 Ready");
  Serial.println("Press SELECT to edit.");
  Serial.println("=========================");
}

void loop() {
  unsigned long now = millis();

  // Select button
  if (buttonPressed(0, now)) {
    handleSelect(now);
  }

  // Four Step buttons
  for (byte i = 0; i < 4; i++) {
    if (buttonPressed(i + 1, now)) {

      if (mode == EDITING) {
        steps[i] = !steps[i];

        Serial.print("Step ");
        Serial.print(i + 1);
        Serial.println(steps[i] ? " ON" : " OFF");

        printPattern();
      }
    }
  }

  // Sequencer playback
  if (mode == PLAYING) {

    if (now - stepStartTime >= STEP_INTERVAL) {
      unsigned long elapsedSteps =
        (now - stepStartTime) / STEP_INTERVAL;

      currentStep =
        (currentStep + elapsedSteps) % 4;

      stepStartTime +=
        elapsedSteps * STEP_INTERVAL;

      Serial.print("Current step: ");
      Serial.println(currentStep + 1);
    }

    bool shouldRun =
      steps[currentStep] &&
      (now - stepStartTime < MOTOR_PULSE);

    setMotor(shouldRun);
  }

  else {
    setMotor(false);
  }

  // Update the four Step LEDs
  updateStepLEDs(now);

  // Built-in D13 status LED
  if (mode == WAITING) {
    digitalWrite(STATUS_LED, LOW);
  }

  else if (mode == EDITING) {
    digitalWrite(
      STATUS_LED,
      ((now / 500) % 2 == 0) ? HIGH : LOW
    );
  }

  else if (mode == PLAYING) {
    digitalWrite(
      STATUS_LED,
      motorRunning ? HIGH : LOW
    );
  }
}
