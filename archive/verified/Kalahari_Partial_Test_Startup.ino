#include <Servo.h>
#include <LiquidCrystal.h>
#include <string.h>
#include <stdio.h>

// Kalahari Orchestra V2.0 -- partial integration test (Mega 2560)
// No Guiro striker hardware or logic; no stepper control.
// IMPORTANT: disconnect mechanical loads before the first servo test.

const byte SELECT_PIN = 2;
const byte BUTTON_PINS[8] = {3,4,5,6,7,8,9,10};
const byte LED_PINS[8] = {41,42,43,44,45,46,47,48};
const byte BPM_PIN = A0;
const byte GUIRO_IN1 = 11, GUIRO_IN2 = 25;
const byte PLAY_TOUCH_PIN = 22, LID_TOUCH_PIN = 23;
const byte KALIMBA_PIN = 27, THUNDER_PIN = 28, LID_PIN = 29;
const byte GUIRO_PWM = 255;

LiquidCrystal lcd(30,31,32,33,34,35);
Servo kalimbaServo, thunderServo, lidServo;

// TEST VALUES ONLY: calibrate against your real mechanisms.
const int KALIMBA_REST = 90, KALIMBA_HIT = 100;
const int THUNDER_REST = 90, THUNDER_HIT = 100;
const int LID_OPEN = 90, LID_CLOSED = 110;
const unsigned long KALIMBA_HIT_MS = 120;
const unsigned long THUNDER_HIT_MS = 150;
const unsigned long DEBOUNCE_MS = 25, LONG_PRESS_MS = 800;

// Debounced input: update once per loop, then read pressed/released events.
struct Input {
  byte pin;
  bool activeLevel, raw, stable, pressed, released;
  unsigned long changedAt;
  void begin(byte p, bool active, byte mode) {
    pin = p; activeLevel = active;
    pinMode(pin, mode);
    raw = stable = (digitalRead(pin) == activeLevel);
    pressed = released = false;
    changedAt = millis();
  }
  void update(unsigned long now) {
    pressed = released = false;
    bool sample = (digitalRead(pin) == activeLevel);
    if (sample != raw) { raw = sample; changedAt = now; }
    if (raw != stable && now - changedAt >= DEBOUNCE_MS) {
      stable = raw; pressed = stable; released = !stable;
    }
  }
};
Input selectButton, stepButtons[8], playTouch, lidTouch;

enum Track { KALIMBA, GUIRO, THUNDER, TRACK_COUNT };
enum RunMode { STOPPED, PLAY_ALL, PREVIEW };
const char* TRACK_NAMES[TRACK_COUNT] = {"Kalimba", "Guiro", "Thunder"};
bool pattern[TRACK_COUNT][8] = {}; // All tracks start empty.
byte selectedTrack = KALIMBA, previewTrack = KALIMBA, currentStep = 0;
RunMode runMode = STOPPED;
bool onStartupScreen = true;
int bpm = 80;
bool lidClosed = false;
bool selectHeld = false, longHandled = false;
bool kalimbaActive = false, thunderActive = false;
unsigned long selectStarted = 0, stepStarted = 0;
unsigned long kalimbaStarted = 0, thunderStarted = 0;
unsigned long lastBpmRead = 0, lastLcd = 0;
char oldLine0[17] = "", oldLine1[17] = "";

void setGuiro(bool on) {
  digitalWrite(GUIRO_IN2, LOW);
  analogWrite(GUIRO_IN1, on ? GUIRO_PWM : 0);
}

void restStrikers() {
  kalimbaServo.write(KALIMBA_REST);
  thunderServo.write(THUNDER_REST);
  kalimbaActive = thunderActive = false;
}

bool trackEnabled(byte track) {
  return runMode == PLAY_ALL || (runMode == PREVIEW && previewTrack == track);
}

void triggerStep(unsigned long now) {
  setGuiro(trackEnabled(GUIRO) && pattern[GUIRO][currentStep]);
  if (trackEnabled(KALIMBA) && pattern[KALIMBA][currentStep]) {
    kalimbaServo.write(KALIMBA_HIT);
    kalimbaStarted = now; kalimbaActive = true;
  }
  if (trackEnabled(THUNDER) && pattern[THUNDER][currentStep]) {
    thunderServo.write(THUNDER_HIT);
    thunderStarted = now; thunderActive = true;
  }
}

void stopPlayback() {
  runMode = STOPPED;
  setGuiro(false);
  restStrikers();
  currentStep = 0;
  // Lid stays at its independently selected position.
}

void startPlayback(RunMode mode, unsigned long now) {
  stopPlayback();
  runMode = mode;
  previewTrack = selectedTrack;
  currentStep = 0;
  stepStarted = now;
  triggerStep(now);
}

void updateActuators(unsigned long now) {
  if (kalimbaActive && now - kalimbaStarted >= KALIMBA_HIT_MS) {
    kalimbaServo.write(KALIMBA_REST);
    kalimbaActive = false;
  }
  if (thunderActive && now - thunderStarted >= THUNDER_HIT_MS) {
    thunderServo.write(THUNDER_REST);
    thunderActive = false;
  }
}

void updateSequencer(unsigned long now) {
  if (runMode == STOPPED) return;
  const unsigned long interval = 60000UL / bpm;
  if (now - stepStarted < interval) return;
  if (runMode == PREVIEW && currentStep == 7) {
    stopPlayback();
    return;
  }
  currentStep = (currentStep + 1) % 8;
  stepStarted = now;
  triggerStep(now);
}

void updateLeds(unsigned long now) {
  for (byte i = 0; i < 8; ++i) {
    bool on = pattern[selectedTrack][i];
    // Flash the playhead, preserving the selected track's pattern.
    if (runMode != STOPPED && i == currentStep &&
        (runMode == PLAY_ALL || selectedTrack == previewTrack) &&
        ((now - stepStarted) / 125UL) % 2 == 0) on = !on;
    digitalWrite(LED_PINS[i], on ? HIGH : LOW);
  }
}

void writeLine(byte row, const char* src, char* old) {
  char line[17];
  memset(line, ' ', 16);
  line[16] = '\0';
  size_t n = strlen(src);
  if (n > 16) n = 16;
  memcpy(line, src, n);
  if (strcmp(line, old) != 0) {
    lcd.setCursor(0, row);
    lcd.print(line);
    memcpy(old, line, 17);
  }
}

void showStartupScreen() {
  writeLine(0, "    KALAHARI", oldLine0);
  writeLine(1, "   ORCHESTRA", oldLine1);
}

void updateLCD(unsigned long now) {
  if (now - lastLcd < 100UL) return;
  lastLcd = now;
  char line0[24], line1[24], bits[9];
  const char* mode = runMode == STOPPED ? "EDIT" :
                     runMode == PLAY_ALL ? "PLAY" : "PREV";
  byte displayTrack = runMode == PREVIEW ? previewTrack : selectedTrack;
  snprintf(line0, sizeof(line0), "%s:%s", mode, TRACK_NAMES[displayTrack]);
  for (byte i = 0; i < 8; ++i) bits[i] = pattern[displayTrack][i] ? '1' : '0';
  bits[8] = '\0';
  snprintf(line1, sizeof(line1), "%s %dBPM", bits, bpm);
  writeLine(0, line0, oldLine0);
  writeLine(1, line1, oldLine1);
}

void setup() {
  pinMode(GUIRO_IN1, OUTPUT);
  pinMode(GUIRO_IN2, OUTPUT);
  setGuiro(false);
  selectButton.begin(SELECT_PIN, LOW, INPUT_PULLUP);
  for (byte i = 0; i < 8; ++i) {
    stepButtons[i].begin(BUTTON_PINS[i], LOW, INPUT_PULLUP);
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }
  playTouch.begin(PLAY_TOUCH_PIN, HIGH, INPUT);
  lidTouch.begin(LID_TOUCH_PIN, HIGH, INPUT);
  // Preload the initial target before enabling the servo outputs.
  kalimbaServo.write(KALIMBA_REST);
  thunderServo.write(THUNDER_REST);
  lidServo.write(LID_OPEN);
  kalimbaServo.attach(KALIMBA_PIN);
  thunderServo.attach(THUNDER_PIN);
  lidServo.attach(LID_PIN);
  bpm = map(analogRead(BPM_PIN), 0, 1023, 40, 120);
  lcd.begin(16, 2);
  showStartupScreen();
}

void loop() {
  unsigned long now = millis();
  selectButton.update(now);
  playTouch.update(now);
  lidTouch.update(now);
  for (byte i = 0; i < 8; ++i) stepButtons[i].update(now);

  if (now - lastBpmRead >= 50UL) {
    lastBpmRead = now;
    bpm = map(analogRead(BPM_PIN), 0, 1023, 40, 120);
  }

  // Welcome screen: consume the first Select press without switching tracks.
  // All inputs are still sampled, but none can trigger playback here.
  if (onStartupScreen) {
    if (selectButton.pressed) {
      onStartupScreen = false;
      selectHeld = false;
      longHandled = false;
      lastLcd = now - 100UL;
      updateLCD(now);
    }
    return;
  }

  // Global play/stop takes priority over Select/preview on the same loop.
  if (playTouch.pressed) {
    if (runMode == STOPPED) startPlayback(PLAY_ALL, now);
    else stopPlayback();
    selectHeld = false;
    longHandled = true;
  } else {
    if (selectButton.pressed) {
      selectStarted = now;
      selectHeld = true;
      longHandled = false;
    }
    if (selectHeld && selectButton.stable && !longHandled &&
        now - selectStarted >= LONG_PRESS_MS) {
      longHandled = true;
      startPlayback(PREVIEW, now);
    }
    if (selectButton.released) {
      if (selectHeld && !longHandled) {
        if (runMode == PREVIEW) stopPlayback();
        selectedTrack = (selectedTrack + 1) % TRACK_COUNT;
      }
      selectHeld = false;
    }
  }

  for (byte i = 0; i < 8; ++i) {
    if (stepButtons[i].pressed)
      pattern[selectedTrack][i] = !pattern[selectedTrack][i];
  }

  if (lidTouch.pressed) {
    lidClosed = !lidClosed;
    lidServo.write(lidClosed ? LID_CLOSED : LID_OPEN);
  }

  updateActuators(now);
  updateSequencer(now);
  updateLeds(now);
  updateLCD(now);
}
