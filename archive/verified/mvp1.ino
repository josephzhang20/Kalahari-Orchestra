
/*
  Physical Computing - MVP 1
  4-Step Mechanical Sequencer

  Board: ELEGOO Arduino Mega 2560 R3

  Buttons:
    Select  -> D22
    Step 1  -> D23
    Step 2  -> D24
    Step 3  -> D25
    Step 4  -> D26

  DRV8833:
    IN1 -> 220 ohm -> D5
    IN2 -> 220 ohm -> D6
    VM / VCC -> External 5V
    GND -> Common GND
    EEP / SLEEP -> 5V
    OUT1 / OUT2 -> DC Motor

  Buttons use INPUT_PULLUP:
    Released = HIGH
    Pressed  = LOW
*/

const byte SELECT_PIN = 22;
const byte STEP_PINS[4] = {23, 24, 25, 26};

const byte MOTOR_IN1 = 5;
const byte MOTOR_IN2 = 6;

const byte LED_PIN = LED_BUILTIN;

// ===== Sequencer settings =====

const unsigned long STEP_INTERVAL = 500;  // ms
const unsigned long MOTOR_PULSE = 200;    // ms

const byte MOTOR_SPEED = 220;  // PWM: 0-255
const unsigned long DEBOUNCE_TIME = 30;

// ===== Operating modes =====

enum Mode {
  WAITING,
  EDITING,
  PLAYING
};

Mode mode = WAITING;

// ===== Step pattern =====

bool steps[4] = {false, false, false, false};

byte currentStep = 0;
unsigned long stepStartTime = 0;

bool motorRunning = false;

// ===== Button debounce =====

const byte ALL_BUTTON_PINS[5] = {
  SELECT_PIN, 23, 24, 25, 26
};

struct ButtonState {
  bool lastReading;
  bool stableState;
  unsigned long lastChange;
};

ButtonState buttons[5];

bool buttonPressed(byte index, unsigned long now) {
  bool reading = digitalRead(ALL_BUTTON_PINS[index]);

  if (reading != buttons[index].lastReading) {
    buttons[index].lastChange = now;
    buttons[index].lastReading = reading;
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

// ===== Motor control =====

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

// ===== Print pattern =====

void printPattern() {
  Serial.print("Pattern: ");

  for (byte i = 0; i < 4; i++) {
    Serial.print(steps[i] ? "1" : "0");
  }

  Serial.println();
}

// ===== Mode control =====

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

// ===== Arduino setup =====

void setup() {
  Serial.begin(115200);

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  analogWrite(MOTOR_IN1, 0);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(LED_PIN, LOW);

  for (byte i = 0; i < 5; i++) {
    pinMode(ALL_BUTTON_PINS[i], INPUT_PULLUP);

    bool initial = digitalRead(ALL_BUTTON_PINS[i]);

    buttons[i].lastReading = initial;
    buttons[i].stableState = initial;
    buttons[i].lastChange = millis();
  }

  Serial.println("==========================");
  Serial.println("4-Step Mechanical Sequencer");
  Serial.println("MVP 1 Ready");
  Serial.println("Press SELECT to edit.");
  Serial.println("==========================");
}

// ===== Arduino main loop =====

void loop() {
  unsigned long now = millis();

  // 1. Read Select button
  if (buttonPressed(0, now)) {
    handleSelect(now);
  }

  // 2. Read four Step buttons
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

  // 3. Playback timing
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

    // Motor runs only during an active step's pulse
    bool shouldRun =
      steps[currentStep] &&
      (now - stepStartTime < MOTOR_PULSE);

    setMotor(shouldRun);
  }

  else {
    setMotor(false);
  }

  // 4. Built-in LED feedback
  if (mode == WAITING) {
    digitalWrite(LED_PIN, LOW);
  }

  else if (mode == EDITING) {
    // Blink slowly while editing
    digitalWrite(
      LED_PIN,
      ((now / 500) % 2 == 0) ? HIGH : LOW
    );
  }

  else if (mode == PLAYING) {
    // LED follows motor pulses
    digitalWrite(
      LED_PIN,
      motorRunning ? HIGH : LOW
    );
  }
}

