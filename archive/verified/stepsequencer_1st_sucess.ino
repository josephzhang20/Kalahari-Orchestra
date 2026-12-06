
/*
 * Kalahari Orchestra V2.0
 * Guiro Step Sequencer - Maximum Motor Output
 * Arduino Mega 2560
 *
 * Step Buttons: Toggle pattern
 * Select (long press): Preview once
 * Touch Sensor: Loop playback / Stop
 * BPM Knob: Adjust tempo
 * Motor: Maximum PWM and full step duration
 */

// ==========================================
// 1. PIN ASSIGNMENT
// ==========================================

const int SELECT_PIN = 2;

const int STEP_PINS[8] = {
  3, 4, 5, 6, 7, 8, 9, 10
};

const int LED_PINS[8] = {
  41, 42, 43, 44, 45, 46, 47, 48
};

const int BPM_PIN = A0;
const int PLAY_TOUCH = 22;

const int MOTOR_IN1 = 11;
const int MOTOR_IN2 = 25;

// ==========================================
// 2. CONFIGURATION
// ==========================================

const int BPM_MIN = 40;
const int BPM_MAX = 120;

// Maximum motor speed
const int MOTOR_SPEED = 255;

const unsigned long LONG_PRESS_MS = 800;
const unsigned long DEBOUNCE_MS = 25;

const bool REVERSE_POT = false;
const bool ENABLE_PLAY_TOUCH = true;

// ==========================================
// 3. BUTTON DEBOUNCING
// ==========================================

struct Button {
  int pin;
  bool activeLow;
  bool raw;
  bool down;
  bool pressed;
  bool released;
  bool armed;

  unsigned long changedAt;
  unsigned long pressedAt;

  bool read() {
    return digitalRead(pin) ==
           (activeLow ? LOW : HIGH);
  }

  void begin(int p, bool low) {
    pin = p;
    activeLow = low;

    pinMode(pin, low ? INPUT_PULLUP : INPUT);

    raw = down = read();
    pressed = released = false;
    armed = !down;

    changedAt = pressedAt = millis();
  }

  void update(unsigned long now) {
    pressed = false;
    released = false;

    bool value = read();

    if (value != raw) {
      raw = value;
      changedAt = now;
    }

    if (raw != down &&
        now - changedAt >= DEBOUNCE_MS) {

      down = raw;

      if (down) {
        pressedAt = now;
        pressed = armed;
      } else {
        released = armed;
        armed = true;
      }
    }
  }
};

Button selectButton;
Button stepButtons[8];
Button playTouch;

// ==========================================
// 4. SEQUENCER STATE
// ==========================================

enum Transport {
  STOPPED,
  PREVIEW,
  LOOP_PLAYBACK
};

void startPlayback(Transport mode,
                   unsigned long now);

Transport transport = STOPPED;

bool pattern[8] = {
  false, false, false, false,
  false, false, false, false
};

int currentStep = 0;
int bpm = 80;

unsigned long stepStarted = 0;
unsigned long stepLength = 750;

bool selectLongHandled = false;

unsigned long bootAt = 0;
unsigned long lastPotRead = 0;

long filteredPot = 512L * 8;

// ==========================================
// 5. MOTOR CONTROL
// ==========================================

void stopMotor() {

  analogWrite(MOTOR_IN1, 0);
  digitalWrite(MOTOR_IN2, LOW);
}

void startMotor() {

  digitalWrite(MOTOR_IN2, LOW);

  // Maximum PWM: 100%
  analogWrite(MOTOR_IN1, MOTOR_SPEED);
}

// ==========================================
// 6. BPM CONTROL
// ==========================================

void serviceTempo(unsigned long now) {

  if (now - lastPotRead < 20) return;

  lastPotRead = now;

  int rawValue = analogRead(BPM_PIN);

  if (REVERSE_POT) {
    rawValue = 1023 - rawValue;
  }

  long target = (long)rawValue * 8;

  if (abs(target - filteredPot) <= 8) {
    filteredPot = target;
  } else {
    filteredPot =
      (filteredPot * 7 + target + 4) / 8;
  }

  bpm = BPM_MIN +
    (((filteredPot + 4) / 8) *
    (BPM_MAX - BPM_MIN) + 511) / 1023;

  bpm = constrain(bpm, BPM_MIN, BPM_MAX);
}

// ==========================================
// 7. SEQUENCER PLAYBACK
// ==========================================

void enterStep(unsigned long now) {

  stepStarted = now;
  stepLength = 60000UL / bpm;

  // Motor runs throughout the entire active step.
  // Consecutive active steps maintain rotation.

  if (pattern[currentStep]) {
    startMotor();
  } else {
    stopMotor();
  }

  Serial.print("Step: ");
  Serial.print(currentStep + 1);

  Serial.print(" | BPM: ");
  Serial.print(bpm);

  Serial.print(" | Guiro: ");
  Serial.println(
    pattern[currentStep] ? "ON" : "OFF"
  );
}

void stopPlayback() {

  transport = STOPPED;

  stopMotor();

  Serial.println("Playback stopped");
}

void startPlayback(
  Transport mode,
  unsigned long now
) {

  stopMotor();

  transport = mode;
  currentStep = 0;

  if (mode == PREVIEW) {
    Serial.println("Preview started");
  } else {
    Serial.println("Loop playback started");
  }

  enterStep(now);
}

void serviceSequencer(unsigned long now) {

  if (transport == STOPPED) return;

  if (now - stepStarted >= stepLength) {

    // Preview plays exactly eight steps
    if (transport == PREVIEW &&
        currentStep == 7) {

      stopPlayback();
      return;
    }

    currentStep = (currentStep + 1) % 8;

    enterStep(now);
  }
}

// ==========================================
// 8. USER INPUT
// ==========================================

void printPattern() {

  Serial.print("Pattern: ");

  for (int i = 0; i < 8; i++) {
    Serial.print(pattern[i] ? "1" : "0");
  }

  Serial.println();
}

void serviceButtons(unsigned long now) {

  selectButton.update(now);

  // Edit pattern when playback is stopped
  for (int i = 0; i < 8; i++) {

    stepButtons[i].update(now);

    if (stepButtons[i].pressed &&
        transport == STOPPED) {

      pattern[i] = !pattern[i];

      printPattern();
    }
  }

  // Select button: long press
  if (selectButton.pressed) {
    selectLongHandled = false;
  }

  if (selectButton.armed &&
      selectButton.down &&
      !selectLongHandled &&
      now - selectButton.pressedAt >=
      LONG_PRESS_MS) {

    selectLongHandled = true;

    if (transport == STOPPED) {
      startPlayback(PREVIEW, now);
    }
    else if (transport == PREVIEW) {
      stopPlayback();
    }
  }

  // Short press stops an active preview
  if (selectButton.released &&
      !selectLongHandled &&
      transport == PREVIEW) {

    stopPlayback();
  }

  // Play / Stop Touch Sensor
  if (ENABLE_PLAY_TOUCH) {

    playTouch.update(now);

    if (now - bootAt < 1000) {

      if (playTouch.down) {
        playTouch.armed = false;
      }

    } else if (playTouch.pressed) {

      if (transport == LOOP_PLAYBACK) {
        stopPlayback();
      } else {
        startPlayback(LOOP_PLAYBACK, now);
      }
    }
  }
}

// ==========================================
// 9. LED FEEDBACK
// ==========================================

void serviceLEDs(unsigned long now) {

  for (int i = 0; i < 8; i++) {

    bool ledState = pattern[i];

    // Flash current playback step
    if (transport != STOPPED &&
        i == currentStep) {

      ledState =
        ((now - stepStarted) / 100) % 2 == 0;
    }

    digitalWrite(
      LED_PINS[i],
      ledState ? HIGH : LOW
    );
  }
}

// ==========================================
// 10. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);

  stopMotor();

  // Disable the other Guiro motor channel
  digitalWrite(12, LOW);
  digitalWrite(26, LOW);
  pinMode(12, OUTPUT);
  pinMode(26, OUTPUT);

  selectButton.begin(SELECT_PIN, true);

  if (ENABLE_PLAY_TOUCH) {
    playTouch.begin(PLAY_TOUCH, false);
  }

  for (int i = 0; i < 8; i++) {

    stepButtons[i].begin(STEP_PINS[i], true);

    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }

  int rawValue = analogRead(BPM_PIN);

  if (REVERSE_POT) {
    rawValue = 1023 - rawValue;
  }

  filteredPot = (long)rawValue * 8;

  bpm = map(
    rawValue, 0, 1023,
    BPM_MIN, BPM_MAX
  );

  bootAt = millis();

  Serial.println("========================");
  Serial.println("Kalahari Orchestra V2.0");
  Serial.println("Guiro - Maximum Output");
  Serial.println("Ready to edit pattern");
  Serial.println("========================");
}

// ==========================================
// 11. MAIN LOOP
// ==========================================

void loop() {

  unsigned long now = millis();

  serviceTempo(now);
  serviceButtons(now);
  serviceSequencer(now);
  serviceLEDs(now);
}
