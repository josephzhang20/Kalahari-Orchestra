/*
  Physical Computing - MVP 3
  Multi-track Mechanical Sequencer + LCD Interface

  Arduino Mega 2560 R3

  Select: D22
  Steps: D23, D24, D25, D26
  Step LEDs: D30, D31, D32, D33

  DRV8833 IN1: D5
  DRV8833 IN2: D6

  LCD RS: D40
  LCD E:  D41
  LCD D4: D42
  LCD D5: D43
  LCD D6: D44
  LCD D7: D45

  Short press SELECT: Change mode
  Long press SELECT: Change instrument (Editing only)
*/

#include <LiquidCrystal.h>

// ================================
// 1. Pin Configuration
// ================================

const byte SELECT_PIN = 12;

const byte STEP_PINS[4] = {
  23, 24, 25, 26
};

const byte STEP_LED_PINS[4] = {
  30, 31, 32, 33
};

const byte MOTOR_IN1 = 5;
const byte MOTOR_IN2 = 6;
const byte STATUS_LED = LED_BUILTIN;

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(40, 41, 42, 43, 44, 45);

// ================================
// 2. Timing Configuration
// ================================

const unsigned long STEP_INTERVAL = 500;
const unsigned long MOTOR_PULSE = 200;
const unsigned long PLAYHEAD_FLASH = 120;
const unsigned long DEBOUNCE_TIME = 30;

const unsigned long LONG_PRESS_TIME = 800;

const byte MOTOR_SPEED = 220;

// ================================
// 3. System Modes
// ================================

enum Mode {
  WAITING,
  EDITING,
  PLAYING
};

Mode mode = WAITING;

// ================================
// 4. Instrument Configuration
// ================================

const byte NUM_INSTRUMENTS = 3;
const byte NUM_STEPS = 4;

const char* instrumentNames[NUM_INSTRUMENTS] = {
  "KALIMBA",
  "THUNDERTUBE",
  "GUIRO"
};

byte selectedInstrument = 0;

// Independent pattern for each instrument
bool patterns[NUM_INSTRUMENTS][NUM_STEPS] = {
  {false, false, false, false},
  {false, false, false, false},
  {false, false, false, false}
};

// ================================
// 5. Playback Variables
// ================================

byte currentStep = 0;

unsigned long stepStartTime = 0;

bool motorRunning = false;

// ================================
// 6. Button States
// ================================

const byte ALL_BUTTON_PINS[5] = {
  SELECT_PIN, 23, 24, 25, 26
};

struct ButtonState {
  bool lastReading;
  bool stableState;
  unsigned long lastChange;
};

ButtonState buttons[5];

// SELECT button timing
unsigned long selectPressTime = 0;

bool selectHeld = false;
bool longPressHandled = false;

// LCD refresh control
bool lcdDirty = true;

// ================================
// 7. Button Debouncing
// ================================

// Returns true when a stable state changes
bool updateButton(byte index, unsigned long now) {

  bool reading = digitalRead(ALL_BUTTON_PINS[index]);

  if (reading != buttons[index].lastReading) {
    buttons[index].lastReading = reading;
    buttons[index].lastChange = now;
  }

  if (now - buttons[index].lastChange >= DEBOUNCE_TIME) {

    if (reading != buttons[index].stableState) {
      buttons[index].stableState = reading;
      return true;
    }
  }

  return false;
}

// Detect a new button press
bool buttonPressed(byte index, unsigned long now) {

  if (updateButton(index, now)) {
    return buttons[index].stableState == LOW;
  }

  return false;
}

// ================================
// 8. Motor Control
// ================================

void setMotor(bool runMotor) {

  if (runMotor == motorRunning) {
    return;
  }

  motorRunning = runMotor;

  digitalWrite(MOTOR_IN2, LOW);

  if (runMotor) {
    analogWrite(MOTOR_IN1, MOTOR_SPEED);
  }

  else {
    analogWrite(MOTOR_IN1, 0);
  }
}

// ================================
// 9. Serial Monitor
// ================================

void printPattern() {

  Serial.print(instrumentNames[selectedInstrument]);
  Serial.print(" Pattern: ");

  for (byte i = 0; i < NUM_STEPS; i++) {

    Serial.print(
      patterns[selectedInstrument][i] ? "1" : "0"
    );
  }

  Serial.println();
}

// ================================
// 10. LCD Display
// ================================

// Print one complete LCD line
// Fill remaining positions with spaces
void printLCDLine(byte row, const char* text) {

  lcd.setCursor(0, row);

  byte i = 0;

  while (i < 16 && text[i] != '\0') {
    lcd.print(text[i]);
    i++;
  }

  while (i < 16) {
    lcd.print(' ');
    i++;
  }
}

void updateLCD() {

  // Only refresh when something changes
  if (!lcdDirty) {
    return;
  }

  lcdDirty = false;

  char line1[17];
  char line2[17];

  // WAITING
  if (mode == WAITING) {

    printLCDLine(0, "GIZMO SEQUENCER");
    printLCDLine(1, "Tap SELECT: Edit");
  }

  // EDITING
  else if (mode == EDITING) {

    snprintf(
      line1,
      sizeof(line1),
      "EDIT %s",
      instrumentNames[selectedInstrument]
    );

    snprintf(
      line2,
      sizeof(line2),
      "%d%d%d%d Hold: Next",
      patterns[selectedInstrument][0],
      patterns[selectedInstrument][1],
      patterns[selectedInstrument][2],
      patterns[selectedInstrument][3]
    );

    printLCDLine(0, line1);
    printLCDLine(1, line2);
  }

  // PLAYING
  else if (mode == PLAYING) {

    snprintf(
      line1,
      sizeof(line1),
      "PLAY %s",
      instrumentNames[selectedInstrument]
    );

    snprintf(
      line2,
      sizeof(line2),
      "Step %d/4: %s",
      currentStep + 1,
      patterns[selectedInstrument][currentStep]
        ? "ON" : "OFF"
    );

    printLCDLine(0, line1);
    printLCDLine(1, line2);
  }
}

// ================================
// 11. Instrument Selection
// ================================

void nextInstrument() {

  selectedInstrument =
    (selectedInstrument + 1) % NUM_INSTRUMENTS;

  Serial.print("Selected instrument: ");
  Serial.println(instrumentNames[selectedInstrument]);

  printPattern();

  lcdDirty = true;
}

// ================================
// 12. Short Press - Change Mode
// ================================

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

  lcdDirty = true;
}

// ================================
// 13. Short / Long Press Detection
// ================================

void handleSelectButton(unsigned long now) {

  bool stateChanged = updateButton(0, now);

  if (stateChanged) {

    // Button just pressed
    if (buttons[0].stableState == LOW) {

      selectPressTime = now;

      selectHeld = true;
      longPressHandled = false;
    }

    // Button just released
    else {

      if (selectHeld && !longPressHandled) {

        unsigned long duration =
          now - selectPressTime;

        if (duration < LONG_PRESS_TIME) {

          handleSelect(now);
        }

        else if (mode == EDITING) {

          nextInstrument();
        }
      }

      selectHeld = false;
    }
  }

  // Detect a long press while button is held
  if (selectHeld &&
      !longPressHandled &&
      buttons[0].stableState == LOW &&
      now - selectPressTime >= LONG_PRESS_TIME) {

    longPressHandled = true;

    if (mode == EDITING) {

      nextInstrument();
    }
  }
}

// ================================
// 14. Step LED Control
// ================================

void updateStepLEDs(unsigned long now) {

  for (byte i = 0; i < NUM_STEPS; i++) {

    bool ledOn = false;

    if (mode == EDITING) {

      ledOn = patterns[selectedInstrument][i];
    }

    else if (mode == PLAYING) {

      ledOn = patterns[selectedInstrument][i];

      // Briefly invert the current step LED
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

// ================================
// 15. Setup
// ================================

void setup() {

  Serial.begin(115200);

  // Motor and status LED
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

  // Configure Step LEDs
  for (byte i = 0; i < NUM_STEPS; i++) {

    pinMode(STEP_LED_PINS[i], OUTPUT);

    digitalWrite(STEP_LED_PINS[i], LOW);
  }

  // Initialize LCD
  lcd.begin(16, 2);

  updateLCD();

  Serial.println("=========================");
  Serial.println("Multi-track Sequencer");
  Serial.println("MVP 3 Ready");
  Serial.println("Short SELECT: Change mode");
  Serial.println("Long SELECT: Next instrument");
  Serial.println("=========================");
}

// ================================
// 16. Main Loop
// ================================

void loop() {

  unsigned long now = millis();

  // SELECT button
  handleSelectButton(now);

  // Step buttons
  for (byte i = 0; i < NUM_STEPS; i++) {

    if (buttonPressed(i + 1, now)) {

      if (mode == EDITING) {

        patterns[selectedInstrument][i] =
          !patterns[selectedInstrument][i];

        Serial.print("Step ");
        Serial.print(i + 1);

        Serial.println(
          patterns[selectedInstrument][i]
            ? " ON" : " OFF"
        );

        printPattern();

        lcdDirty = true;
      }
    }
  }

  // Sequencer playback
  if (mode == PLAYING) {

    if (now - stepStartTime >= STEP_INTERVAL) {

      unsigned long elapsedSteps =
        (now - stepStartTime) / STEP_INTERVAL;

      currentStep =
        (currentStep + elapsedSteps) % NUM_STEPS;

      stepStartTime += elapsedSteps * STEP_INTERVAL;

      Serial.print("Current step: ");
      Serial.println(currentStep + 1);

      lcdDirty = true;
    }

    bool shouldRun =
      patterns[selectedInstrument][currentStep] &&
      (now - stepStartTime < MOTOR_PULSE);

    setMotor(shouldRun);
  }

  else {

    setMotor(false);
  }

  // Update Step LEDs
  updateStepLEDs(now);

  // Update LCD if necessary
  updateLCD();

  // Built-in status LED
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