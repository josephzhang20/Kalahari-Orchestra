/* KALAHARI ORCHESTRA V2.0 — Arduino Mega 2560
 * Prompt: user-defined V2.0 interaction, 3 tracks, 6 actuators, 8 steps;
 * review prior MVP3 and mechanical attachments, generate modular firmware.
 * REVIEW / CALIBRATE / TEST before use. See README.
 */
#include <Arduino.h>
#include <LiquidCrystal.h>
#include <Servo.h>

// 1. PIN MAP ---------------------------------------------------------------
const uint8_t SELECT_PIN = 2;
const uint8_t STEP_PINS[8] = {3,4,5,6,7,8,9,10};
const uint8_t LED_PINS[8] = {41,42,43,44,45,46,47,48};
const uint8_t PLAY_TOUCH = 22, LID_TOUCH = 23, STRIKER_TOUCH = 24;
const uint8_t SCRAPE_PWM = 11, SCRAPE_OTHER = 25;
const uint8_t GUIRO_HIT_PWM = 12, GUIRO_HIT_OTHER = 26;
const uint8_t PLUCK_PIN = 27, THUNDER_HIT_PIN = 28, LID_PIN = 29;
LiquidCrystal lcd(30,31,32,33,34,35); // RS, E, LCD D4,D5,D6,D7
const uint8_t COIL_PINS[4] = {36,37,38,39}; // ULN2003 IN1..IN4, assumed
const uint8_t BPM_PIN = A0;

// 2. CALIBRATION — TEAMMATE: validate before setting each flag true ---------
const bool ENABLE_KALIMBA = false;
const bool ENABLE_SCRAPER = false;
const bool ENABLE_GUIRO_STRIKER = false;
const bool ENABLE_THUNDER_HIT = false;
const bool ENABLE_LID = false;
// All false: LCD, LEDs, controls and sequencer still work; no motor motion.
// The rail starts at a MANUALLY established zero on EVERY reset. No homing sensor.
// Replace all seven zero placeholders with measured half-step offsets.
const long NOTE_POS[7] = {0,0,0,0,0,0,0};
const long RAIL_MIN = 0, RAIL_MAX = 0; // TODO measured safe bounds
const bool RAIL_REVERSE = false;
const unsigned long RAIL_STEP_US = 3000; // provisional, tune unloaded
const unsigned long RAIL_SETTLE_MS = 35;
const bool HOLD_RAIL_COILS = true; // false only if rail cannot drift; check current
const uint8_t PLUCK_REST = 90, PLUCK_HIT = 90; // TODO measured angles
const uint8_t THUNDER_REST = 90, THUNDER_HIT = 90; // TODO measured angles
const uint8_t LID_OPEN = 90, LID_CLOSED = 90; // TODO measured angles
const unsigned long PLUCK_HIT_MS = 100, PLUCK_RETURN_MS = 120;
const unsigned long THUNDER_HIT_MS = 100, THUNDER_RETURN_MS = 120;
const uint8_t SCRAPE_PWM_SLOW = 130, SCRAPE_PWM_FAST = 220;
const uint8_t GUIRO_HIT_PWM_SLOW = 130, GUIRO_HIT_PWM_FAST = 220;
const unsigned long SCRAPE_MAX_MS = 350; // TODO duration of a safe scrape
// Guiro striker assumes a continuously rotating crank/cam, not a hard-stop arm.
const int BPM_MIN = 40, BPM_MAX = 120;
const bool REVERSE_POT = false; // set true if clockwise lowers BPM
const unsigned long LONG_PRESS_MS = 800, DEBOUNCE_MS = 25;
const unsigned long TOUCH_STARTUP_MS = 1000;

// 3. INPUT HANDLING --------------------------------------------------------
class Input {
 public:
  uint8_t pin; bool activeLow, raw, down, pressed, released, armed;
  unsigned long changed, downAt;
  void begin(uint8_t p, bool low) {
    pin=p; activeLow=low; pinMode(pin, low ? INPUT_PULLUP : INPUT);
    raw=down=read(); pressed=released=false; armed=!down;
    changed=downAt=millis();
  }
  bool read() { return digitalRead(pin)==(activeLow ? LOW : HIGH); }
  void update(unsigned long now) {
    pressed=released=false;
    bool v=read();
    if(v!=raw) { raw=v; changed=now; }
    if(raw!=down && now-changed>=DEBOUNCE_MS) {
      down=raw;
      if(down) { downAt=now; pressed=armed; }
      else { released=armed; armed=true; }
    }
  }
};
Input selectButton, stepButton[8], playTouch, lidTouch, strikerTouch;
unsigned long bootAt;
bool selectLongHandled=false;

// 4. PATTERNS AND UI STATE --------------------------------------------------
enum Instrument { KALIMBA, GUIRO, THUNDER };
enum Page { WELCOME, EDIT, CHOOSE_NOTE };
enum Transport { STOPPED, PREVIEW, ORCHESTRA };
const char* const NAMES[3] = {"Kalimba","Guiro","ThunderTube"};
// 0 = rest; Kalimba 1..7 = note index; other tracks 1 = hit.
uint8_t pattern[3][8] = {};
Instrument selected=KALIMBA;
Page page=WELCOME;
Transport transport=STOPPED;
// Explicit declarations prevent Arduino prototype generation from hiding enum types.
bool trackPlays(Instrument i);
void startTransport(Transport mode,unsigned long now);
uint8_t noteStep=0, pendingNote=0;
uint8_t playStep=0;
unsigned long stepStarted=0, stepLength=500;
bool stepRunning=false;
int bpm=80;
long filteredPot=512L*8;
unsigned long lastPot=0;

// 5. ACTUATOR MODULES ------------------------------------------------------
Servo plucker, thunderServo, lidServo;
bool kalimbaReady=false, thunderReady=false, lidReady=false, lidClosed=false;
// A flag alone is insufficient for positional devices: reject blank calibration.
bool anglesOK(uint8_t a,uint8_t b) { return a<=180 && b<=180 && a!=b; }
bool railConfigOK() {
  if(RAIL_MIN>0 || RAIL_MAX<0 || RAIL_MAX<=RAIL_MIN || RAIL_STEP_US<1000) return false;
  for(uint8_t i=0;i<7;i++) {
    if(NOTE_POS[i]<RAIL_MIN || NOTE_POS[i]>RAIL_MAX) return false;
    for(uint8_t j=0;j<i;j++) if(NOTE_POS[i]==NOTE_POS[j]) return false;
  }
  return true;
}
void initOutput(uint8_t p) { digitalWrite(p,LOW); pinMode(p,OUTPUT); }
void dcStop(uint8_t pwm,uint8_t other) { analogWrite(pwm,0); digitalWrite(other,LOW); }
void dcRun(uint8_t pwm,uint8_t other,uint8_t duty) { digitalWrite(other,LOW); analogWrite(pwm,duty); }
uint8_t tempoPWM(uint8_t slow,uint8_t fast) { return (uint8_t)map(bpm,BPM_MIN,BPM_MAX,slow,fast); }

// One non-blocking half-step at a time. No Stepper.step() / delay().
const uint8_t HALF_STEP[8] = {1,3,2,6,4,12,8,9};
long railPosition=0, railTarget=0;
uint8_t railPhase=0;
unsigned long railLastUs=0, railArrivedAt=0;
bool railEnergized=false;
void railOff() {
  for(uint8_t i=0;i<4;i++) digitalWrite(COIL_PINS[i],LOW);
  railEnergized=false;
}
void railDrive() {
  uint8_t mask=HALF_STEP[railPhase];
  for(uint8_t i=0;i<4;i++) digitalWrite(COIL_PINS[i],(mask>>i)&1);
  railEnergized=true;
}
void railMoveTo(long target,unsigned long now) {
  if(!kalimbaReady || target<RAIL_MIN || target>RAIL_MAX) return;
  if(railTarget!=target) { railTarget=target; railArrivedAt=now; }
  if(!railEnergized) { railDrive(); railLastUs=micros(); railArrivedAt=now; }
}
void serviceRail(unsigned long now) {
  if(!kalimbaReady || railPosition==railTarget) return;
  unsigned long us=micros();
  if(us-railLastUs<RAIL_STEP_US) return;
  railLastUs=us;
  int8_t dir=railTarget>railPosition ? 1 : -1;
  int8_t electrical=RAIL_REVERSE ? -dir : dir;
  railPhase=(railPhase+8+electrical)&7;
  railDrive(); railPosition+=dir;
  if(railPosition==railTarget) railArrivedAt=now;
}
void railCancel() {
  railTarget=railPosition;
  if(!HOLD_RAIL_COILS) railOff();
}

enum HitPhase { HIT_IDLE, HIT_OUT, HIT_RETURN };
struct ServoHit {
  Servo* servo; bool ready; uint8_t rest, hit; unsigned long outMs, returnMs, since;
  HitPhase phase;
  void begin(Servo& s,uint8_t pin,bool enable,uint8_t r,uint8_t h,unsigned long a,unsigned long b) {
    servo=&s; ready=enable; rest=r; hit=h; outMs=a; returnMs=b; phase=HIT_IDLE; since=0;
    if(ready) { servo->write(rest); servo->attach(pin); }
  }
  void trigger(unsigned long now) {
    if(!ready || phase!=HIT_IDLE) return;
    servo->write(hit); phase=HIT_OUT; since=now;
  }
  void service(unsigned long now) {
    if(phase==HIT_OUT && now-since>=outMs) {
      servo->write(rest); phase=HIT_RETURN; since=now;
    } else if(phase==HIT_RETURN && now-since>=returnMs) phase=HIT_IDLE;
  }
  void stop(unsigned long now) {
    if(phase==HIT_OUT) { servo->write(rest); phase=HIT_RETURN; since=now; }
  }
};
ServoHit kalHit, tubeHit;
bool scrapeActive=false, notePending=false;
unsigned long scrapeStart=0, scrapeDuration=0;
void stopScrape() { dcStop(SCRAPE_PWM,SCRAPE_OTHER); scrapeActive=false; }
void startScrape(unsigned long now,unsigned long duration) {
  if(!ENABLE_SCRAPER) return;
  scrapeDuration=min(SCRAPE_MAX_MS,duration*3/5);
  scrapeStart=now; scrapeActive=true;
  dcRun(SCRAPE_PWM,SCRAPE_OTHER,tempoPWM(SCRAPE_PWM_SLOW,SCRAPE_PWM_FAST));
}
void setLid(bool closed) {
  lidClosed=closed;
  if(lidReady) lidServo.write(closed ? LID_CLOSED : LID_OPEN);
}
void serviceManual(bool touchesReady) {
  // Independent live effects; striker follows touch level, not a toggle.
  if(touchesReady && strikerTouch.armed && strikerTouch.down && ENABLE_GUIRO_STRIKER)
    dcRun(GUIRO_HIT_PWM,GUIRO_HIT_OTHER,tempoPWM(GUIRO_HIT_PWM_SLOW,GUIRO_HIT_PWM_FAST));
  else dcStop(GUIRO_HIT_PWM,GUIRO_HIT_OTHER);
}
void initActuators() {
  initOutput(SCRAPE_PWM); initOutput(SCRAPE_OTHER);
  initOutput(GUIRO_HIT_PWM); initOutput(GUIRO_HIT_OTHER);
  for(uint8_t i=0;i<4;i++) initOutput(COIL_PINS[i]);
  kalimbaReady=ENABLE_KALIMBA && railConfigOK() && anglesOK(PLUCK_REST,PLUCK_HIT);
  thunderReady=ENABLE_THUNDER_HIT && anglesOK(THUNDER_REST,THUNDER_HIT);
  lidReady=ENABLE_LID && anglesOK(LID_OPEN,LID_CLOSED);
  kalHit.begin(plucker,PLUCK_PIN,kalimbaReady,PLUCK_REST,PLUCK_HIT,PLUCK_HIT_MS,PLUCK_RETURN_MS);
  tubeHit.begin(thunderServo,THUNDER_HIT_PIN,thunderReady,THUNDER_REST,THUNDER_HIT,THUNDER_HIT_MS,THUNDER_RETURN_MS);
  if(lidReady) { lidServo.write(LID_OPEN); lidServo.attach(LID_PIN); }
  if(ENABLE_KALIMBA && !kalimbaReady) Serial.println(F("Kalimba calibration invalid; disabled"));
  if(ENABLE_THUNDER_HIT && !thunderReady) Serial.println(F("Thunder hit calibration invalid; disabled"));
  if(ENABLE_LID && !lidReady) Serial.println(F("Lid calibration invalid; disabled"));
}

// 6. SHARED MUSICAL TRANSPORT -----------------------------------------------
// One step = one beat. All tracks share the same step index and clock.
unsigned long beatMs() { return 60000UL/(unsigned long)bpm; }
bool trackPlays(Instrument i) { return transport==ORCHESTRA || (transport==PREVIEW && selected==i); }
void prepositionNext(unsigned long now) {
  if(!kalimbaReady || !trackPlays(KALIMBA) || kalHit.phase!=HIT_IDLE || notePending) return;
  for(uint8_t offset=1;offset<=8;offset++) {
    if(transport==PREVIEW && playStep+offset>=8) break;
    uint8_t n=pattern[KALIMBA][(playStep+offset)%8];
    if(n) { railMoveTo(NOTE_POS[n-1],now); return; }
  }
}
void enterStep(unsigned long now) {
  stepStarted=now; stepLength=beatMs(); stepRunning=true;
  Serial.print(transport==PREVIEW ? F("Preview step ") : F("Orchestra step "));
  Serial.print(playStep+1); Serial.print(F(" / BPM ")); Serial.println(bpm);
  stopScrape(); notePending=false;
  if(trackPlays(GUIRO) && pattern[GUIRO][playStep]) startScrape(now,stepLength);
  if(trackPlays(THUNDER) && pattern[THUNDER][playStep] && stepLength>=THUNDER_HIT_MS+THUNDER_RETURN_MS)
    tubeHit.trigger(now);
  if(kalimbaReady && trackPlays(KALIMBA)) {
    uint8_t n=pattern[KALIMBA][playStep];
    if(n) { notePending=true; railMoveTo(NOTE_POS[n-1],now); }
    else prepositionNext(now);
  }
}
void stopTransport(unsigned long now) {
  transport=STOPPED; stepRunning=false; notePending=false;
  stopScrape(); kalHit.stop(now); tubeHit.stop(now); railCancel();
  // Independent lid retains position; manual striker still follows touch.
}
void startTransport(Transport mode,unsigned long now) {
  stopTransport(now); transport=mode; playStep=0; stepRunning=false;
  // Before beat 1, move to the first note of the selected pattern, if any.
  if(kalimbaReady && trackPlays(KALIMBA)) {
    for(uint8_t i=0;i<8;i++) if(pattern[KALIMBA][i]) {
      railMoveTo(NOTE_POS[pattern[KALIMBA][i]-1],now); return;
    }
  }
}
void serviceTransport(unsigned long now) {
  if(transport==STOPPED) return;
  if(!stepRunning) {
    if(kalHit.phase!=HIT_IDLE || tubeHit.phase!=HIT_IDLE) return;
    if(kalimbaReady && trackPlays(KALIMBA) &&
       (railPosition!=railTarget || now-railArrivedAt<RAIL_SETTLE_MS)) return;
    enterStep(now); return;
  }
  if(now-stepStarted>=stepLength) {
    if(notePending) Serial.println(F("Kalimba note skipped: rail too slow"));
    notePending=false;
    if(transport==PREVIEW && playStep==7) { stopTransport(now); return; }
    playStep=(playStep+1)%8; enterStep(now);
  }
  if(notePending) {
    unsigned long remaining=stepLength-min(stepLength,now-stepStarted);
    if(remaining<PLUCK_HIT_MS+PLUCK_RETURN_MS) {
      notePending=false; Serial.println(F("Kalimba note skipped: insufficient time"));
    } else if(railPosition==railTarget && now-railArrivedAt>=RAIL_SETTLE_MS && kalHit.phase==HIT_IDLE) {
      kalHit.trigger(now); notePending=false;
    }
  }
  if(!notePending) prepositionNext(now);
}
void serviceActuators(unsigned long now) {
  kalHit.service(now); tubeHit.service(now); serviceRail(now);
  if(scrapeActive && now-scrapeStart>=scrapeDuration) stopScrape();
}

// 7. USER INTERACTION ------------------------------------------------------
void finishNote() {
  // A newly activated step is committed only if a note is chosen.
  pattern[KALIMBA][noteStep]=pendingNote; page=EDIT;
}
void shortSelect(unsigned long now) {
  if(transport==ORCHESTRA) return; // use PLAY touch to stop all
  if(transport==PREVIEW) stopTransport(now);
  if(page==WELCOME) { page=EDIT; selected=KALIMBA; }
  else if(page==CHOOSE_NOTE) finishNote();
  else selected=(Instrument)((selected+1)%3);
}
void longSelect(unsigned long now) {
  if(page!=EDIT || transport==ORCHESTRA) return;
  if(transport==PREVIEW) stopTransport(now);
  else startTransport(PREVIEW,now);
}
void stepPressed(uint8_t i) {
  if(transport!=STOPPED || page==WELCOME) return;
  if(page==CHOOSE_NOTE) { pendingNote=(i==7)?0:i+1; return; }
  uint8_t& cell=pattern[selected][i];
  if(cell) cell=0;
  else if(selected==KALIMBA) { noteStep=i; pendingNote=0; page=CHOOSE_NOTE; }
  else cell=1;
}
void serviceInputs(unsigned long now) {
  selectButton.update(now);
  for(uint8_t i=0;i<8;i++) stepButton[i].update(now);
  playTouch.update(now); lidTouch.update(now); strikerTouch.update(now);
  if(selectButton.pressed) selectLongHandled=false;
  if(selectButton.armed && selectButton.down && !selectLongHandled && now-selectButton.downAt>=LONG_PRESS_MS) {
    selectLongHandled=true; longSelect(now);
  }
  if(selectButton.released && !selectLongHandled) {
    if(now-selectButton.downAt>=LONG_PRESS_MS) longSelect(now); else shortSelect(now);
  }
  for(uint8_t i=0;i<8;i++) if(stepButton[i].pressed) stepPressed(i);
  bool ready=now-bootAt>=TOUCH_STARTUP_MS;
  if(!ready) {
    // Require release after sensor startup if already touched.
    if(playTouch.down) playTouch.armed=false;
    if(lidTouch.down) lidTouch.armed=false;
    if(strikerTouch.down) strikerTouch.armed=false;
  } else {
    if(playTouch.pressed) {
      if(transport==ORCHESTRA) stopTransport(now);
      else {
        if(page==CHOOSE_NOTE) finishNote();
        if(page==WELCOME) { selected=KALIMBA; page=EDIT; }
        startTransport(ORCHESTRA,now);
      }
    }
    if(lidTouch.pressed) setLid(!lidClosed);
  }
  serviceManual(ready);
}
void serviceTempo(unsigned long now) {
  if(now-lastPot<20) return;
  lastPot=now;
  int value=analogRead(BPM_PIN);
  if(REVERSE_POT) value=1023-value;
  long target=(long)value*8;
  if(abs(target-filteredPot)<=8) filteredPot=target;
  else filteredPot=(filteredPot*7+target+4)/8;
  bpm=BPM_MIN+(int)((((filteredPot+4)/8)*(BPM_MAX-BPM_MIN)+511)/1023);
  bpm=constrain(bpm,BPM_MIN,BPM_MAX);
}

// 8. LCD + LED FEEDBACK ----------------------------------------------------
// LCD1602 = 16 characters per line. Scroll long welcome strings in software.
char lastTop[17]="", lastBottom[17]="";
unsigned long lastDisplay=0;
void padded(char* dest,const char* src) {
  uint8_t i=0; for(;i<16 && src[i];i++) dest[i]=src[i];
  for(;i<16;i++) dest[i]=' ';
  dest[16]='\0';
}
void marquee(char* dest,const char* msg,unsigned long now) {
  uint8_t len=strlen(msg), off=0;
  if(len>16) {
    uint8_t extra=len-16;
    unsigned long slot=(now/500)%(extra+6);
    if(slot<3) off=0; else if(slot<(unsigned long)extra+3) off=slot-2; else off=extra;
  }
  padded(dest,msg+off);
}
void serviceDisplay(unsigned long now) {
  if(now-lastDisplay<100) return;
  lastDisplay=now;
  char top[17], bottom[17], tmp[32];
  if(transport!=STOPPED) {
    if(transport==ORCHESTRA) snprintf(tmp,sizeof(tmp),"Play all %3dBPM",bpm);
    else snprintf(tmp,sizeof(tmp),"Try:%s",NAMES[selected]);
    padded(top,tmp);
    if(!stepRunning) padded(bottom,"Preparing...");
    else if(transport==ORCHESTRA) { snprintf(tmp,sizeof(tmp),"Step %u/8 T:stop",(unsigned int)playStep+1); padded(bottom,tmp); }
    else { snprintf(tmp,sizeof(tmp),"Step %u/8 %3dBPM",(unsigned int)playStep+1,bpm); padded(bottom,tmp); }
  } else if(page==WELCOME) {
    marquee(top,"Kalahari Orchestra",now-bootAt);
    marquee(bottom,"Press S for instrument",now-bootAt);
  } else if(page==CHOOSE_NOTE) {
    snprintf(tmp,sizeof(tmp),"Choose note S%u",(unsigned int)noteStep+1); padded(top,tmp);
    // '-' = null/rest; LED shows selected choice; S commits and returns.
    padded(bottom,"1234567- S:back");
  } else {
    snprintf(tmp,sizeof(tmp),"Edit:%s",NAMES[selected]); padded(top,tmp);
    for(uint8_t i=0;i<8;i++) tmp[i]=pattern[selected][i]?'1':'0';
    strcpy(tmp+8," S:next"); padded(bottom,tmp);
  }
  if(strcmp(top,lastTop)) { lcd.setCursor(0,0); lcd.print(top); strcpy(lastTop,top); }
  if(strcmp(bottom,lastBottom)) { lcd.setCursor(0,1); lcd.print(bottom); strcpy(lastBottom,bottom); }
}
void serviceLEDs(unsigned long now) {
  for(uint8_t i=0;i<8;i++) {
    bool lit=false;
    if(transport!=STOPPED) {
      if(stepRunning) {
        bool active=transport==PREVIEW ? pattern[selected][i]!=0 :
          (pattern[KALIMBA][i] || pattern[GUIRO][i] || pattern[THUNDER][i]);
        lit=i==playStep ? ((now-stepStarted)/100)%2==0 : active;
      }
    } else if(page==EDIT) lit=pattern[selected][i]!=0;
    else if(page==CHOOSE_NOTE) lit=(i==7 ? pendingNote==0 : pendingNote==i+1);
    digitalWrite(LED_PINS[i],lit?HIGH:LOW);
  }
}

// 9. ARDUINO ENTRY POINTS --------------------------------------------------
void setup() {
  Serial.begin(115200);
  initActuators();
  selectButton.begin(SELECT_PIN,true);
  for(uint8_t i=0;i<8;i++) { stepButton[i].begin(STEP_PINS[i],true); initOutput(LED_PINS[i]); }
  playTouch.begin(PLAY_TOUCH,false); lidTouch.begin(LID_TOUCH,false); strikerTouch.begin(STRIKER_TOUCH,false);
  lcd.begin(16,2);
  int raw=analogRead(BPM_PIN); if(REVERSE_POT) raw=1023-raw;
  filteredPot=(long)raw*8; bpm=map(raw,0,1023,BPM_MIN,BPM_MAX);
  bootAt=millis(); lastDisplay=bootAt-100;
  serviceDisplay(bootAt);
  Serial.println(F("Kalahari Orchestra V2.0 - see calibration flags"));
}
void loop() {
  unsigned long now=millis();
  serviceTempo(now); serviceInputs(now); serviceActuators(now);
  serviceTransport(now); serviceLEDs(now); serviceDisplay(now);
}
