# Kalahari Orchestra — V2.0

**DE2 Physical Computing (Gizmo) | Dyson School of Design Engineering | Imperial College London**  
Design specification: 2 December 2026 · Platform: Arduino Mega 2560 (ELEGOO-compatible)  
**Release status:** Integration firmware; mechanical calibration and on-device verification pending.  
This expanded README is a technical handover for both team members. It describes the interaction, firmware architecture, mathematical relationships, pin allocation, hardware assumptions, and remaining integration work. The Arduino sketch itself is unchanged in this documentation revision.

## Contents

1. [Project overview](#1-project-overview)
2. [Hardware and actuator responsibilities](#2-hardware-and-actuator-responsibilities)
3. [User interaction and LCD screens](#3-user-interaction-and-lcd-screens)
4. [Pattern and note storage](#4-pattern-and-note-storage)
5. [Capacitive touch controls](#5-capacitive-touch-controls)
6. [Tempo control and BPM mathematics](#6-tempo-control-and-bpm-mathematics)
7. [Firmware architecture and synchronisation](#7-firmware-architecture-and-synchronisation)
8. [Kalimba transmission and mechanical calculations](#8-kalimba-transmission-and-mechanical-calculations)
9. [Actuator calibration and integration](#9-actuator-calibration-and-integration)
10. [Complete Arduino pin assignment](#10-complete-arduino-pin-assignment)
11. [Electrical integration and safety](#11-electrical-integration-and-safety)
12. [Arduino IDE setup and testing procedure](#12-arduino-ide-setup-and-testing-procedure)
13. [Acceptance tests and troubleshooting](#13-acceptance-tests-and-troubleshooting)
14. [Source code organisation and handover](#14-source-code-organisation-and-handover)
15. [Verification status and limitations](#15-verification-status-and-limitations)
16. [References and AI acknowledgement](#16-references-and-ai-acknowledgement)

## 1. Project overview

Kalahari Orchestra is an interactive, electromechanical musical instrument that lets a user compose an eight-step rhythmic pattern across three acoustic instruments: Kalimba, Guiro and ThunderTube. The user programs each instrument separately, previews it, and then plays the three tracks together using a shared musical clock. The Kalimba additionally allows a different pitch (physical tine) to be assigned to each active step.

Two independent capacitive controls allow the user to change the ThunderTube's acoustic character and add live Guiro strikes during performance. A potentiometer changes the overall tempo. The sound is produced by the physical instruments rather than digitally synthesised audio.

| System element | Quantity | Purpose |
|---|---:|---|
| Acoustic instruments | 3 | Kalimba, Guiro, ThunderTube |
| Sequencer tracks | 3 | One per instrument |
| Steps | 24 | Eight per track, played on a common eight-step timeline |
| Kalimba note choices | 7 + rest | One tine per active step |
| Mechanical actuators | 6 | Three positional servos, two DC motors, one stepper |
| Mechanical push buttons | 9 | Eight step/note buttons plus Select (S) |
| LEDs | 8 | One per step/note button; none for Select |
| TTP223 touch sensors | 3 | Orchestra transport, lid toggle, manual striker |
| Potentiometer | 1 | Global BPM control (separate LCD contrast adjustment required) |
| Character LCD | 1 | 16 columns × 2 rows, parallel HD44780-compatible interface assumed |
| Microcontroller | 1 | Arduino Mega 2560 |

**Design principle:** three sequenced sound-producing functions, plus two independent live effects. The six motors are not six independent musical tracks; the Kalimba requires two coordinated actuators to produce a single note.

## 2. Hardware and actuator responsibilities

| Instrument | Actuator | Mechanical purpose | Control source |
|---|---|---|---|
| Kalimba | Stepper motor | Move the plucker carriage along the rail to the selected tine | Note index in the Kalimba track |
| Kalimba | Positional servo | Sweep the plucker across the tine, then return to rest | Kalimba step, after positioning |
| Guiro | DC scraper motor | Scrape the ridged surface to produce sound | Guiro track |
| Guiro | DC striker motor | Strike the Guiro using the assumed rotating mechanism | Dedicated TTP223, hold to run |
| ThunderTube | Positional servo | Strike the lower spring to excite the instrument | ThunderTube track |
| ThunderTube | Positional servo | Open/close the upper lid to alter the sound | Dedicated TTP223, toggle |

The mechanism assignments above are the team's intended V2.0 design. The actual motor models, mechanical travel, safe angles and stroke timings must be confirmed against the assembled instrument. The current implementation assumes a ULN2003-driven unipolar stepper, DRV8833-style DC motor drivers and standard positional servos; these are not verified part identifications.

## 3. User interaction and LCD screens

### 3.1 Power-on and welcome screen

When the Arduino is powered on or reset, all three patterns are initialised to zero and the LCD displays the following messages:

```text
Kalahari Orchestra
Press S for instrument
```

The text contains 18 and 22 characters respectively, while the LCD1602 can display only 16 characters per row. Therefore the sketch uses software-controlled scrolling (marquee) for the two welcome strings, rather than permanently truncating or changing the wording. The two rows scroll independently at 500 ms increments with pauses at each end.

The first visible 16-character portion is approximately:

```text
+----------------+
|Kalahari Orchest|
|Press S for inst|
+----------------+
```

**Power-switch requirement:** switching on the power board must also power or reset the Arduino if the welcome screen is expected to appear each time. If the Mega remains powered via USB, switching only the motor supply will not reset the program. The present sketch does not detect motor-supply power cycling.

### 3.2 Instrument selection cycle

A short press of Select enters the Kalimba editor from the welcome screen. Subsequent short presses cycle continuously through the instruments:

```mermaid
flowchart LR
    W[Welcome] -->|Short S| K[Edit: Kalimba]
    K -->|Short S| G[Edit: Guiro]
    G -->|Short S| T[Edit: ThunderTube]
    T -->|Short S| K
    K -->|Enable empty step| N[Choose note]
    N -->|Short S: commit| K
```

Text equivalent: Welcome → Kalimba → Guiro → ThunderTube → Kalimba → … . The note-selection screen is a sub-page of the Kalimba editor, not an additional instrument in the cycle. Switching between instruments preserves the existing patterns for the current power session.

The edit pages are formatted to fit the 16-character display:

```text
+----------------+  +----------------+  +----------------+
|Edit:Kalimba    |  |Edit:Guiro      |  |Edit:ThunderTube|
|00000000 S:next |  |00000000 S:next |  |00000000 S:next |
+----------------+  +----------------+  +----------------+
```

`0` means inactive/rest; `1` means active. The eight digits correspond, from left to right, to the eight physical buttons and LEDs. `S:next` means press Select to advance to the next instrument. Guiro and ThunderTube buttons toggle the corresponding step directly between 0 and 1.

### 3.3 Kalimba note selection

Kalimba steps require a pitch as well as an on/off state. Pressing an inactive step opens the note page, without committing it until the user confirms a selection. Example: enable Step 4 and assign Note 6.

```text
+----------------+
|Edit:Kalimba    |
|00000000 S:next |
+----------------+
        | Button 4
        v
+----------------+
|Choose note S4  |
|1234567- S:back |
+----------------+
        | Button 6, then Select
        v
+----------------+
|Edit:Kalimba    |
|00010000 S:next |
+----------------+
```

| Note-page input | Result |
|---|---|
| Buttons 1–7 | Select physical tine index 1–7; selected LED illuminates |
| Button 8 (`-`) | Select null/rest; LED 8 illuminates |
| Short Select | Commit the pending choice and return to Kalimba editing |
| Long Select | No action on this page |

There is no assumed musical mapping such as C–D–E–F–G–A–B. The team must identify the actual seven tines and their pitches, then label the buttons accordingly. Initially, null is selected; returning without choosing a note leaves the step inactive. To change an existing active step's note, switch that step off and then on again to reopen the note page.

### 3.4 Single-instrument preview

Hold Select for at least **800 ms** on an edit screen to start a preview of that instrument. The preview plays one complete eight-step cycle, including rests, and then returns automatically to the same editor. It does not erase the pattern.

```text
+----------------+
|Try:Kalimba     |
|Step 1/8  80BPM |
+----------------+
```

A further long press stops the preview; a short press stops it and advances to the next instrument. The button release after a recognised long press does not also trigger a short press. The independent manual touch effects remain available; preview isolates the sequenced tracks, not those manual effects.

### 3.5 Full orchestra playback

Touch the Play/Stop TTP223 once to start the full orchestra. All three tracks are read against the same step index. Playback repeats Step 1 through Step 8 until the user touches Play/Stop again.

```text
+----------------+
|Play all  80BPM |
|Step 1/8 T:stop |
+----------------+
```

The LCD may first display `Preparing...` while the Kalimba carriage is being positioned. Pressing Play on the note page commits the pending note first; pressing Play from Welcome enters the Kalimba editor and starts the orchestra (initially with empty patterns). During orchestra playback, step editing and Select actions are locked to avoid accidental changes. The potentiometer and the independent touch effects remain active.

**Transport Stop is not an emergency power cut.** It stops the sequenced scraper, cancels pending Kalimba rail movement and commands striking servos to return if needed. The lid retains its selected position, the manual striker follows touch, and rail coils may remain energised. A physical power cut-off is required for an emergency.

### 3.6 LED feedback

| Mode | LED behaviour |
|---|---|
| Welcome / preparing playback | All off |
| Edit | Each active step is illuminated |
| Choose note | Only the chosen note LED (or LED 8 for null) is illuminated |
| Preview | Active steps of the selected track are illuminated; current playhead blinks |
| Orchestra playback | Union of active steps across all three tracks; current playhead blinks |

All mechanical buttons are debounced in software (25 ms). Touch modules also pass through the debounced input class, with a 1 s startup guard and release-to-arm behaviour for already active sensors.

## 4. Pattern and note storage

A single two-dimensional array stores the three independent tracks:

```cpp
uint8_t pattern[3][8] = {};
```

The first index identifies the instrument (`KALIMBA`, `GUIRO`, `THUNDER`); the second identifies a step (0–7 in C++, corresponding to user-facing steps 1–8).

| Track | Step 1 | Step 2 | Step 3 | Step 4 | Step 5 | Step 6 | Step 7 | Step 8 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Kalimba | 1 | 0 | 3 | 6 | 0 | 2 | 0 | 7 |
| Guiro | 1 | 0 | 1 | 0 | 1 | 0 | 1 | 0 |
| ThunderTube | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 1 |

This is an illustrative pattern, not a preloaded song. At Step 4, for example, Kalimba plays Note 6, Guiro is silent, and ThunderTube strikes. At Step 1, Kalimba and Guiro are both scheduled to sound.

Kalimba cells hold 0 for rest or 1–7 for a physical tine; the other tracks hold only 0 or 1. On the LCD, nonzero values are displayed as `1`, so the illustrative Kalimba row is `10110101`. The selected pitch is still retained internally. All data are held in RAM: no EEPROM storage or power-loss recovery is implemented.

## 5. Capacitive touch controls

All three TTP223 modules are assumed to be configured for **direct (momentary), active-HIGH output**. Verify each module's solder-jumper configuration and logic level before connecting. The firmware implements toggle behaviour for the first two sensors, rather than relying on a hardware-latching module.

| Sensor | Pin | Touch behaviour | Release behaviour |
|---|---|---|---|
| Play/Stop | D22 | Rising edge toggles full orchestra playback | No action |
| ThunderTube lid | D23 | Rising edge toggles open/closed | No action |
| Guiro striker | D24 | Runs the DC striker while held | Stops motor command |

The lid starts logically open at reset. If its actuator is calibrated and enabled, the servo is commanded to the open position. Lid movement is independent of the ThunderTube spring-strike track.

The Guiro striker is a live performance effect. The code continuously drives the striker DC motor while the sensor is held; repeated physical impacts require a mechanically suitable rotating cam/crank or equivalent. One touch does not guarantee exactly one impact, and stopping motor drive does not guarantee instant mechanical stopping because of inertia. If the mechanism requires a controlled single stroke, position feedback or reciprocation, replace its actuator controller with the tested team implementation.

Both manual controls can operate while the sequencer is stopped, during preview, or during full playback. Only the Play/Stop sensor controls the shared transport.

## 6. Tempo control and BPM mathematics

### 6.1 Step duration

In V2.0, one sequencer step is defined as **one musical beat**. The default adjustable range is 40–120 beats per minute (BPM). The eight-step loop therefore contains eight beats.

$$
T_{step}=\frac{60}{BPM}\;\text{s}=\frac{60000}{BPM}\;\text{ms}
$$

$$
T_{loop}=8T_{step}=\frac{480000}{BPM}\;\text{ms}
$$

| Tempo (BPM) | Duration of one step (ms) | Duration of eight steps (s) |
|---:|---:|---:|
| 40 | 1500 | 12.0 |
| 60 | 1000 | 8.0 |
| 80 | 750 | 6.0 |
| 100 | 600 | 4.8 |
| 120 | 500 | 4.0 |

These are nominal musical durations, excluding initial preparation and small software/mechanical delays. The code uses integer milliseconds, so fractional step times are truncated. This is an eight-beat loop, not an eight-eighth-note loop.

### 6.2 Potentiometer mapping

The potentiometer wiper is connected to A0. With the normal Mega ADC reference and a potentiometer spanning GND to the ADC supply, `analogRead()` returns a value from 0 to 1023. The nominal linear mapping is

$$
BPM=BPM_{min}+\frac{ADC}{1023}(BPM_{max}-BPM_{min})
$$

For 40–120 BPM, this becomes approximately `40 + 80 × ADC / 1023`. The sketch samples the potentiometer every 20 ms, applies an exponential-style smoothing filter and rounds/clamps the result. If clockwise rotation decreases BPM, swap the two outer potentiometer connections with power off or set `REVERSE_POT = true` (not both).

A changed BPM is used to calculate the next step's duration; the duration of the step already in progress is not retroactively changed. This avoids repeatedly rescheduling the current beat as the knob moves. The playback LCD may display the newly read BPM before it takes effect at the next step.

### 6.3 What changes physically when BPM changes?

| Actuator | Effect of increased BPM |
|---|---|
| Kalimba stepper | Less time available to move between tines; calibrated half-step speed remains fixed |
| Kalimba plucker servo | Scheduled notes can occur more frequently; strike/return timing remains calibrated |
| Guiro scraper DC | Higher commanded PWM at the start of a scrape and potentially shorter scrape window |
| Guiro striker DC | Higher commanded PWM while touched; repeated strikes depend on mechanism |
| ThunderTube spring servo | Active beats occur more frequently; fixed strike and return timing |
| ThunderTube lid servo | Independent manual position control; no tempo-dependent movement |

For the two DC motors the code maps the BPM range to PWM values 130–220 (0–255 scale), subject to later calibration:

$$
D_{PWM}=\frac{PWM}{255}\times100\%
$$

This gives approximately 51–86% duty cycle. Motor rotational speed is not necessarily proportional to duty cycle under varying mechanical load. The scraper's burst duration is `min(SCRAPE_MAX_MS, 0.6 × stepLength)`, currently capped at 350 ms. It is not a closed-loop angular displacement command.

Ordinary positional servos are commanded by angle; `Servo.write()` does not directly set motor shaft speed. This implementation changes musical event frequency, not the inherent travel speed of each servo. The stepper's rate is also deliberately independent of the tempo. Actual performance limits must be measured before keeping the full 40–120 BPM range.

### 6.4 LCD contrast after MVP3

In MVP3 the potentiometer was used to adjust the LCD contrast. The V2.0 tempo potentiometer now feeds A0. The LCD VO terminal still needs its own suitable contrast voltage, preferably set by a second potentiometer or trimmer. Do not leave VO floating or connect the tempo wiper simultaneously to VO unless deliberately designing a different circuit.

## 7. Firmware architecture and synchronisation

### 7.1 Non-blocking control

The Arduino uses a cooperative, non-blocking main loop. `millis()` tracks musical timing, debouncing, servo phases and DC burst duration; `micros()` schedules individual stepper half-steps. The sketch does not use blocking `delay()` calls or `Stepper.step()` to wait for an entire motion.

```mermaid
flowchart TD
    I[Buttons and touch sensors] --> U[UI state machine]
    P[BPM potentiometer] --> M[Shared musical transport]
    U --> D[3 x 8 pattern array]
    D --> M
    M --> K[Kalimba rail and plucker]
    M --> G[Guiro scraper]
    M --> T[ThunderTube spring striker]
    I --> L[Manual lid and Guiro striker]
    U --> F[LCD and LED feedback]
    M --> F
```

At each pass, `loop()` executes `serviceTempo()`, `serviceInputs()`, `serviceActuators()`, `serviceTransport()`, `serviceLEDs()` and `serviceDisplay()`. Motor actions advance in small increments rather than monopolising the processor.

Two orthogonal state machines are used:

| State machine | States | Responsibility |
|---|---|---|
| UI page | `WELCOME`, `EDIT`, `CHOOSE_NOTE` | Decide what buttons and display mean |
| Transport | `STOPPED`, `PREVIEW`, `ORCHESTRA` | Decide which tracks play and when |

The servo striking controllers have a separate `HIT_IDLE → HIT_OUT → HIT_RETURN → HIT_IDLE` state sequence. These are timed commands, not position feedback.

### 7.2 Shared clock and concurrent instrument control

There is one global `playStep` and one `stepLength`. When a new beat begins, the scheduler reads all eligible tracks at that same index and dispatches their actions. For example, it can start a Guiro scraping burst and a ThunderTube servo strike while scheduling a Kalimba note. They do not wait for each other's full movement to complete.

This is concurrent control on a single microcontroller, not three independent processors. The software issues requests in quick succession; actual audible onsets can differ due to motor travel, inertia, servo stroke and serial/display overhead. Beat timing is based on the current loop time at each transition, so small timing drift is possible. Precise acoustic alignment has not been measured or compensated.

### 7.3 Kalimba pre-positioning

The Kalimba cannot make a note until the carriage reaches the selected tine and the plucker is ready. To reduce delay:

1. Before playback starts, the carriage moves to the first active note, if any. The transport waits for settling and any previous strike to finish.
2. During each active beat, the plucker strikes only after the carriage reaches the target and the rail settling time has elapsed.
3. After the strike returns to its rest state, the controller searches ahead for the next active note and moves towards it, including during rest steps.
4. Orchestra mode searches across the loop boundary; preview stops after its eighth beat and does not prepare another loop.
5. If a pending note cannot be completed in its allocated beat, it is skipped and the event is reported on the Serial Monitor. The other instruments keep their clock rather than waiting for Kalimba.

```text
Illustrative timeline (not measured motion data)

Beat:        |    1    |    2    |    3    |    4    |    5    |
Kalimba:     | Note A  |  Rest   |  Rest   | Note B  | Note C  |
Plucker:     | hit/ret |         |         | hit/ret | hit/ret |
Rail:        |    ---- move towards B ---->|   -> C  |         |
Other tracks:|  read   |  read   |  read   |  read   |  read   |
```

When the next tine has not been reached by the next beat, the code can still play the note later within that beat if sufficient time remains. A skipped or late note is therefore possible: pre-positioning improves the available time but does not guarantee rhythmically exact notes.

## 8. Kalimba transmission and mechanical calculations

### 8.1 What the supplied CAD/printing files can and cannot establish

The team supplied `pulleykalimba.gcode.3mf`, `tubetoprint.gcode.3mf`, two Kalimba mechanism videos and the overall project render. The sliced 3MF files can provide geometry or print dimensions of individual parts; the videos and render help explain the mechanism concept. They are not a complete calibrated assembly or a motor-control program. Printer G-code describes the printer's own toolpath, not the movements required of the Orchestra's motors.

The actual pulley tooth count, belt pitch, motor gearing, seven tine coordinates relative to the carriage, travel limits, horn alignment and required contact force are not established by this firmware handover. No measured values have been inferred from the render or substituted for calibration.

### 8.2 Belt-drive displacement

For a toothed pulley and belt with no slip, a pulley with $Z$ teeth and tooth pitch $p$ (mm) advances the belt by one pulley circumference in pitch-length terms:

$$
L_{rev}=Zp\;\text{mm per pulley revolution}
$$

Let:

| Symbol | Meaning |
|---|---|
| $N$ | Motor command increments per motor revolution, in the actual stepping mode (half-steps for this implementation) |
| $G$ | Motor revolutions per pulley revolution, including any gearbox or additional reduction |
| $Z$ | Pulley tooth count |
| $p$ | Belt tooth pitch in mm |
| $x_i$ | Signed displacement from the established carriage zero to tine $i$, in mm |

Then:

$$
S=\frac{NG}{Zp}\;\text{command increments/mm}
$$

$$
n_i=\operatorname{round}(x_i S)
$$

Here $n_i$ is the absolute position to store in `NOTE_POS[i-1]` if tine indices are 1–7. If the motor specification already gives output-shaft steps per revolution, do not multiply by its internal gear ratio again. Any additional reduction must still be included. This calculation assumes a simple belt-drive carriage with a 1:1 belt-to-carriage displacement; modify it if the actual linkage differs.

**Illustrative calculation only:** if a motor/pulley combination has 400 command increments per pulley revolution, a 20-tooth pulley and 2 mm belt pitch, then $S=400/(20\times2)=10$ increments/mm. A tine 12 mm from zero would be at 120 increments. These are hypothetical values, not measurements or recommendations for this project. Do not copy them into the firmware without verifying the actual mechanism.

In practice, measure carriage displacement for a known number of increments and refine the positions under real load. Backlash, belt stretch, slip, missed steps and nonuniform tine spacing can all affect repeatability.

### 8.3 Motion-time budget

For a constant half-step interval $t_h$ in milliseconds and two tine targets $n_i$ and $n_j$, an ideal lower-bound motion estimate is

$$
T_{move}\approx |n_j-n_i|t_h
$$

A conservative budget for sequentially moving, settling, striking and returning is

$$
T_{required}\approx T_{move}+T_{settle}+T_{strike}+T_{return}
$$

For consecutive active beats with no useful earlier positioning time, require approximately

$$
BPM\lesssim\frac{60000}{T_{required}}
$$

The actual allowable tempo depends on where the carriage is when each beat starts, and how much positioning can be completed before the deadline. Add a margin for loop overhead, motor dynamics and audible onset accuracy. This is a first-pass estimate, not a guaranteed scheduler or a calibration result.

The current placeholders are `RAIL_STEP_US = 3000` (3 ms per half-step), `RAIL_SETTLE_MS = 35`, `PLUCK_HIT_MS = 100` and `PLUCK_RETURN_MS = 120`. At 120 BPM, a 500 ms beat leaves nominally 245 ms for movement after allocating 255 ms to settling and the strike cycle. At 3 ms per half-step this is about 81 half-steps, assuming no overhead or previous motion. This example demonstrates why the maximum tempo may need reducing, especially for consecutive notes on distant tines.

### 8.4 Position reference and safe travel

The current rail controller is open-loop. It counts commanded half-steps; it does not measure the real carriage position. There is no limit switch or homing routine in V2.0. Before every reset/power-up with the rail enabled, establish the same physical zero with the system safely de-energised. Do not force a geared motor or move the carriage against resistance; use a mechanically appropriate referencing procedure. If the carriage slips or the motor stalls, stop and re-reference.

`RAIL_MIN` and `RAIL_MAX` are software bounds relative to zero; they must reflect measured safe travel and include zero. All seven note positions must be unique and within those bounds. A homing sensor and physical end protection are recommended for a more robust final system, but are not implemented here.

## 9. Actuator calibration and integration

### 9.1 Safe default configuration

The sketch intentionally ships with all five motor-group enable flags disabled. Kalimba is one group because its two actuators must be coordinated.

```cpp
const bool ENABLE_KALIMBA = false;
const bool ENABLE_SCRAPER = false;
const bool ENABLE_GUIRO_STRIKER = false;
const bool ENABLE_THUNDER_HIT = false;
const bool ENABLE_LID = false;
```

The LCD, inputs, LEDs, pattern storage and musical transport can be tested without motor power. Positional calibration checks reject identical servo angles, invalid rail bounds and duplicate or out-of-range tine positions. These checks are basic sanity tests, not a substitute for physical clearance and current checks. DC motor groups do not have equivalent mechanical validation; never enable them solely because the code compiles.

### 9.2 Calibration parameter register

| Parameter(s) | Current value | Team action |
|---|---|---|
| `NOTE_POS[7]` | Seven zeros | Measure seven absolute half-step positions |
| `RAIL_MIN`, `RAIL_MAX` | 0, 0 | Establish safe software travel limits |
| `RAIL_REVERSE` | false | Confirm sign and direction of carriage movement |
| `RAIL_STEP_US` | 3000 µs | Determine reliable half-step interval under load |
| `RAIL_SETTLE_MS` | 35 ms | Measure time to settle accurately |
| `HOLD_RAIL_COILS` | true | Confirm holding current, temperature and drift risk |
| `PLUCK_REST`, `PLUCK_HIT` | 90°, 90° | Find safe rest and pluck angles |
| `PLUCK_HIT_MS`, `PLUCK_RETURN_MS` | 100, 120 ms | Measure outward and return timing |
| `THUNDER_REST`, `THUNDER_HIT` | 90°, 90° | Find safe spring-strike angles |
| `THUNDER_HIT_MS`, `THUNDER_RETURN_MS` | 100, 120 ms | Measure spring strike and return timing |
| `LID_OPEN`, `LID_CLOSED` | 90°, 90° | Measure safe open/closed angles |
| `SCRAPE_PWM_SLOW`, `SCRAPE_PWM_FAST` | 130, 220 | Establish safe reliable duty range |
| `SCRAPE_MAX_MS` | 350 ms | Measure suitable scrape duration |
| `GUIRO_HIT_PWM_SLOW`, `GUIRO_HIT_PWM_FAST` | 130, 220 | Calibrate live striker duty range |
| `BPM_MIN`, `BPM_MAX` | 40, 120 | Confirm achievable musical tempo range |
| `REVERSE_POT` | false | Reverse input mapping if required |
| `LONG_PRESS_MS`, `DEBOUNCE_MS` | 800, 25 ms | UI timing; adjust only after interaction tests |
| `TOUCH_STARTUP_MS` | 1000 ms | Verify startup behaviour of actual modules |

### 9.3 Kalimba — stepper and plucker servo

Confirm the stepper and driver model before applying power. The supplied rail module generates four-output half-step patterns for a presumed five-wire unipolar motor (e.g. 28BYJ-48 with ULN2003). A bipolar motor with STEP/DIR driver or a different coil interface needs a replacement rail controller. Confirm coil order, direction and electrical ratings rather than assuming the example motor.

Test carriage movement at a conservative rate, record its seven tine coordinates, and enter the measured note table. Test the servo without the plucker contacting the tines initially; then calibrate the rest and strike angles and the return time. Ensure the plucker clears all tines during horizontal carriage movement. Record the actual pitch for each tine if pitch-labelled controls are desired.

| Note button | Actual pitch / tine | Displacement from zero (mm) | Absolute half-step target | Verified |
|---:|---|---:|---:|---|
| 1 | TBD | TBD | TBD | [ ] |
| 2 | TBD | TBD | TBD | [ ] |
| 3 | TBD | TBD | TBD | [ ] |
| 4 | TBD | TBD | TBD | [ ] |
| 5 | TBD | TBD | TBD | [ ] |
| 6 | TBD | TBD | TBD | [ ] |
| 7 | TBD | TBD | TBD | [ ] |

The stepper may remain energised to maintain its position, including during Stop. Disabling coil hold may reduce current but is only appropriate if the carriage cannot drift and position can still be trusted. The firmware does not home or verify that a note actually sounded.

### 9.4 Guiro — scraper DC motor

The current controller uses a timed, unidirectional PWM burst on each active step. It assumes a rotary or crank mechanism that can safely run in that direction without hitting a hard stop. Test direction, startup duty, sound quality, travel and burst duration with the mechanism unloaded first. A timed burst does not ensure exactly one scrape, one revolution or a fixed stopping position. If the mechanism requires reversal or a defined home position, replace `startScrape()` / `stopScrape()` and associated service logic with a tested feedback-aware controller.

### 9.5 Guiro — manual striker DC motor

Confirm that continuous rotation creates repeated safe strikes, with sufficient clearance and a suitable duty range. Test both short touches and sustained touches. The code commands motor stop on release, but physical coasting may continue. If a single-stroke mechanism is used instead of a continuous crank/cam, replace `serviceManual()` with the actual controller. Do not drive a hard-stop mechanism continuously.

### 9.6 ThunderTube — spring-striking servo

With the linkage initially disconnected, establish servo direction and safe angle limits. Reconnect carefully and find the rest and strike angles that excite the spring without jamming or excessive impact. Measure outward and return times. The scheduler triggers a strike only when the configured full stroke duration fits the beat and the controller is idle; otherwise a strike may be omitted. The firmware does not sense contact or spring vibration.

### 9.7 ThunderTube — lid servo

Measure open and closed angles at the actual horn and linkage, including clearance from the tube rim. Test the servo with the linkage disconnected before applying load. Ensure the servo is not stalled against an end stop in either position, since it may continue holding torque. Touch the lid sensor repeatedly and confirm alternate closed/open movement. The lid is a timbre control, independent of the sequencer, and retains its last requested position when playback stops.

## 10. Complete Arduino pin assignment

The allocation preserves the team's proposed D2–D10 buttons and D41–D48 LEDs. It also reserves two PWM pins for DC motor control and keeps D0/D1 available for USB serial. The source file is the authoritative pin map for this firmware.

### 10.1 Buttons and LEDs

| Button | Mega input | Associated LED | Mega output |
|---|---|---|---|
| Select | D2 | None | — |
| Step / Note 1 | D3 | LED 1 | D41 |
| Step / Note 2 | D4 | LED 2 | D42 |
| Step / Note 3 | D5 | LED 3 | D43 |
| Step / Note 4 | D6 | LED 4 | D44 |
| Step / Note 5 | D7 | LED 5 | D45 |
| Step / Note 6 | D8 | LED 6 | D46 |
| Step / Note 7 | D9 | LED 7 | D47 |
| Step / Note 8 | D10 | LED 8 | D48 |

### 10.2 Sensors

| Component / signal | Mega pin | Input type |
|---|---|---|
| TTP223 Play/Stop OUT | D22 | Digital, active HIGH |
| TTP223 Lid OUT | D23 | Digital, active HIGH |
| TTP223 Guiro striker OUT | D24 | Digital, active HIGH |
| BPM potentiometer wiper | A0 | Analog |

### 10.3 Actuators and motor drivers

| Component / signal | Mega pin |
|---|---|
| Guiro scraper driver AIN1 | D11 (PWM) |
| Guiro scraper driver AIN2 | D25 |
| Guiro striker driver BIN1 | D12 (PWM) |
| Guiro striker driver BIN2 | D26 |
| Kalimba plucker servo signal | D27 |
| ThunderTube spring servo signal | D28 |
| ThunderTube lid servo signal | D29 |
| Kalimba ULN2003 IN1 | D36 |
| Kalimba ULN2003 IN2 | D37 |
| Kalimba ULN2003 IN3 | D38 |
| Kalimba ULN2003 IN4 | D39 |

The DC controller assumes two-input H-bridge channels (DRV8833 style): one PWM input and the other held LOW in the selected direction, both LOW to stop drive. Driver sleep/enable, supply and motor-output connections depend on the exact breakout board; the firmware does not allocate a separate enable signal. If other drivers are used, check their truth tables and adapt the module.

### 10.4 LCD1602 (parallel, four-bit mode)

| LCD terminal | Mega pin / connection |
|---|---|
| RS | D30 |
| E | D31 |
| D4 | D32 |
| D5 | D33 |
| D6 | D34 |
| D7 | D35 |
| RW | GND |
| VO | Separate contrast adjustment |
| VSS / VDD | GND / rated LCD supply |
| Backlight A/K | Per LCD module rating and resistor requirements |

```cpp
LiquidCrystal lcd(30, 31, 32, 33, 34, 35);
```

LCD terminals D4–D7 are not Arduino pins D4–D7. This mapping is for a parallel LCD and is not compatible unchanged with an I2C backpack. Confirm the display used in the actual assembly.

### 10.5 Allocation summary

37 of the Mega's 54 numbered digital pins are assigned, plus analog input A0. The remaining numbered digital pins are D0–D1, D13–D21, D40 and D49–D53; not all are equally suitable for every future peripheral. The pin map does not include a homing switch, current sensor or driver enable control. These may be allocated later if needed without changing the functional specification.

## 11. Electrical integration and safety

This is a signal allocation and integration guide, not a fully verified wiring schematic. Exact component models, driver breakout labels, ratings and power topology must be confirmed before soldering.

- Use `INPUT_PULLUP` for mechanical buttons: connect each button between its input and common GND. Pressed reads LOW. The TTP223 inputs use active-HIGH digital logic instead.
- Each LED requires its own series resistor (e.g. 330–470 Ω, subject to the LED rating and desired current). Connect the LED with correct polarity and check aggregate GPIO current.
- Never power DC motors, servos or stepper coils directly from Arduino GPIO. Use correctly rated drivers and an appropriate motor supply. All signal-referenced supplies need common ground.
- Do not rely on the Mega onboard regulator or USB output to supply the six actuators. Avoid USB/external 5 V back-feeding. Verify how the power board switch controls the Mega and motor supply.
- Driver inputs must be held in a safe state during MCU reset and power sequencing; check the actual breakout's pull-down and enable arrangement. Firmware initialisation alone cannot guarantee a safe reset state. Check module voltage compatibility and motor transient suppression/decoupling.
- The module's Lecture 3 (p. 7) states the default project supply limit is 5 V / 2 A. The handbook requires appropriate approval for departures from permitted DC supply conditions. Do not increase the supply rating or bypass protective limits without tutor approval.
- Measure total current during representative simultaneous operation and account for motor starting/stall peaks, servo holding current, stepper coil current and logic loads. Do not deliberately stall a mechanism to obtain a measurement; use manufacturer data or a safe supervised test. Six actuators may exceed the available power budget even if each works independently.
- Test with clear access to a physical power cut-off. Guard pinch points, keep fingers clear of moving linkages and do not leave the mechanism powered unattended during calibration.

The existing software has no current sensing, jam detection, verified homing, or emergency-stop input. Enabling all motor groups is not proof that combined operation is electrically or mechanically safe.

## 12. Arduino IDE setup and testing procedure

### 12.1 Load the project

1. Extract the ZIP and retain the folder name `Kalahari_Orchestra_V2_0` so it matches `Kalahari_Orchestra_V2_0.ino`.
2. Open the `.ino` file in Arduino IDE. Install/select the Arduino AVR Boards package and select **Arduino Mega or Mega 2560**, processor **ATmega2560** if prompted.
3. Ensure the official Arduino `LiquidCrystal` and `Servo` libraries are installed (Library Manager if required). `Arduino.h` is supplied by the core. No external stepper library is needed for this version.
4. With motor power disconnected, confirm all five `ENABLE_...` flags remain `false`.
5. Connect the Mega via USB, choose its port, press Verify, and resolve any compilation errors. Upload only after the build succeeds. Open Serial Monitor at 115200 baud.

### 12.2 Interface-first commissioning

With motors unpowered, test the welcome screen, short/long Select, note choice, independent patterns, preview, full transport, touch inputs and tempo. Use the Serial Monitor to inspect the shared step index and BPM. Only enabled, calibrated Kalimba motion can produce rail-related note-skip messages; interface-only testing does not prove physical timing.

### 12.3 Mechanical commissioning sequence

Test and calibrate each motor/driver individually with a suitably controlled test setup before integrating it into the main sketch. Start at low tempo and conservative settings with unobstructed mechanisms. Enter the measured parameters in Section 2 of the source and enable only the group being verified. Positional actuator flags may cause movement immediately at reset as servos move to their configured rest/open positions.

After individual tests, integrate two tracks at a time, then all three. Test the worst expected note transition (distant tines on consecutive beats), simultaneous active beats, and the two live effects. Measure supply behaviour and acoustic timing under representative load. Only raise the maximum tempo if the mechanism and power supply remain reliable.

## 13. Acceptance tests and troubleshooting

### 13.1 Interface acceptance checklist

| ID | Test action | Expected result | Hardware result |
|---|---|---|---|
| UI-01 | Reset Mega | Scrolling welcome screen, all steps cleared | [ ] |
| UI-02 | Short S four times from Welcome | Kalimba → Guiro → ThunderTube → Kalimba | [ ] |
| UI-03 | Kalimba Button 4, Note 6, short S | Step 4 on, Note 6 stored, LED 4 on | [ ] |
| UI-04 | Activate another step, select Button 8, short S | Null/rest; corresponding step remains off | [ ] |
| UI-05 | Toggle active Kalimba step off/on | Note page opens again when re-enabled | [ ] |
| UI-06 | Edit Guiro/ThunderTube; cycle back | Each track retains its own eight-step pattern | [ ] |
| UI-07 | Hold S ≥800 ms on Edit | Selected track previews for one cycle | [ ] |
| UI-08 | Release S after long press | No extra instrument switch | [ ] |
| UI-09 | Short/long S during preview | Stop and advance / stop and remain | [ ] |
| UI-10 | Touch Play twice | First starts looping all tracks, second stops | [ ] |
| UI-11 | Press step/Select during full playback | No pattern edit or instrument switch | [ ] |
| UI-12 | Rotate tempo knob both directions | Clockwise increases BPM, reverse decreases | [ ] |
| UI-13 | Touch lid twice | Logical closed then open; check motion once enabled | [ ] |
| UI-14 | Touch and release striker | Drive only while held once enabled | [ ] |
| UI-15 | Reset after creating a pattern | All patterns cleared (expected RAM behaviour) | [ ] |

### 13.2 Mechanical and electrical acceptance checklist

- [ ] Confirm every actuator model, driver model and voltage/current rating.
- [ ] Verify all six actuator movements individually, including safe startup/rest behaviour.
- [ ] Establish repeatable rail zero, seven tine positions and safe travel bounds.
- [ ] Confirm all servo rest/strike/open/closed angles and timings without stalls.
- [ ] Verify safe scraper duration, motor PWM range and striker's repeatable motion.
- [ ] Play consecutive distant Kalimba notes and inspect skipped-note logs.
- [ ] Check all tracks start together at low BPM; measure and assess acoustic onset differences.
- [ ] Verify all three tracks and manual effects together within the approved power budget.
- [ ] Confirm reliable transport Stop and independently verify the physical power cut-off.
- [ ] Complete real Arduino IDE Verify and Upload, then record hardware test results.

### 13.3 Troubleshooting guide

| Symptom | Likely checks |
|---|---|
| LCD backlight on but no text | VO contrast, RS/E and D4–D7 wiring, RW grounded, correct display type |
| Welcome screen does not reappear after switch | Mega still powered via USB; switch only controls motor supply |
| Button behaves in reverse or always on | `INPUT_PULLUP`, common ground, correct tactile switch terminal pair |
| Touch toggles twice or remains active | TTP223 output mode, solder jumpers, active-HIGH polarity, startup guard, supply noise |
| BPM decreases clockwise | Change `REVERSE_POT` or swap outer pot terminals, not both |
| LED order differs from LCD | Check D41–D48 and physical button order, LED polarity/resistor |
| Interface works but no motor moves | Enable flags intentionally false; verify calibration and drivers before enabling |
| Enabled Kalimba or servo remains disabled | Read Serial Monitor for invalid calibration; check distinct angles, rail bounds and note positions |
| Stepper vibrates / misses notes | Check driver type, coil order, half-step speed, mechanical load, belt and supply; stop if jammed |
| Kalimba sounds wrong tine | Re-establish zero, check sign, measured note table, backlash or missed steps |
| `Kalimba note skipped` in Serial Monitor | Reduce BPM; measure travel/settling/strike time and optimise mechanism |
| Guiro scraper not one complete stroke | Timed PWM is open-loop; calibrate duration or add appropriate position feedback |
| Mega resets when several motors move | Stop testing; check power budget, voltage dips, grounding and supply topology with tutor |
| Manual striker continues when orchestra stopped | Expected if touch is still held; release it. If it continues uncommanded, cut power and investigate |

## 14. Source code organisation and handover

| Source section | Responsibility | Key symbols / functions |
|---|---|---|
| 1. Pin map | Hardware signal allocation | `STEP_PINS`, `LED_PINS`, `COIL_PINS`, `lcd` |
| 2. Calibration | Enable flags and adjustable hardware settings | `NOTE_POS`, `RAIL_MIN/MAX`, angle and timing constants |
| 3. Input handling | Debounce, edge detection, press duration | `Input`, `serviceInputs()` |
| 4. Patterns and UI state | Musical data and UI/transport states | `pattern`, `Page`, `Transport`, `Instrument` |
| 5. Actuator modules | Rail, servos, DC drivers, manual effects | `serviceRail()`, `ServoHit`, `startScrape()`, `serviceManual()`, `setLid()` |
| 6. Shared musical transport | Clock, track dispatch and pre-positioning | `beatMs()`, `enterStep()`, `prepositionNext()`, `serviceTransport()` |
| 7. User interaction | Short/long press, step toggles, note selection, tempo | `shortSelect()`, `longSelect()`, `stepPressed()`, `finishNote()`, `serviceTempo()` |
| 8. LCD and LEDs | Screen formatting and visual feedback | `serviceDisplay()`, `serviceLEDs()` |
| 9. Entry points | Initialisation and cooperative scheduling | `setup()`, `loop()` |

The intended handover boundary is the hardware configuration and actuator modules. If a teammate already has working mechanism-specific code, preserve the interaction and pattern/transport sections where possible, and adapt their mechanism code into non-blocking actuator functions. Do not paste a blocking motor loop or long `delay()` into `loop()`; this would compromise the shared clock and touch responsiveness.

Before merging, communicate the exact motor/driver model, pin requirements, safe initial state, note position table, direction, servo angles, timing, PWM settings, whether a limit/home sensor exists, and the highest reliably tested tempo. Update the pin table if any allocation changes.

## 15. Verification status and limitations

| Subsystem | Current status |
|---|---|
| UI, pattern storage, note selection, transport and feedback | Implemented in sketch |
| Touch and BPM logic | Implemented; actual module and knob polarity not verified |
| Six actuator controllers | Implemented for assumed hardware; all groups disabled by default |
| Mechanical calibration | Pending; no measured positions or angles supplied |
| Host-side mock C++ tests | Reported as completed during the initial firmware preparation; not repeated for this README revision |
| Actual AVR compilation / Arduino IDE Verify | Not yet confirmed |
| Real hardware and acoustic synchronisation | Not tested in this handover |
| Combined current demand / power compliance | Not verified |
| Homing, closed-loop motor position, current or jam sensing | Not implemented |

V2.0 refers to the team's final **functional design specification**, not a claim that the physical prototype is validated. Documentation examples, default BPM limits, servo angles, half-step rate, PWM range, motor driver assumptions, one-cycle preview, editing lock and manual-effects independence are either illustrative or software design decisions that the team should review. The sketch remains the same as the original V2.0 delivery; this revision expands documentation only.

## 16. References and AI acknowledgement

**Project materials:** team-provided V2.0 interaction description (2 December 2026), prior MVP3 interface assumptions, overall render `PHOTO-2026-11-29-18-12-33.jpg`, sliced files `pulleykalimba.gcode.3mf` and `tubetoprint.gcode.3mf`, and mechanism videos `VIDEO-2026-12-02-17-18-30.mp4` and `VIDEO-2026-12-02-20-29-20.mp4`. No unverified dimensions from these materials are used as motor commands.

**Course references:** Physical Computing (Gizmo) Module Handbook 2026–27, v1.1, Section 8 (project safety and scope) and Section 11 (AI policy); Lecture 3, *Sensors, Actuators and State Machines*, p. 7 (project supply limits and mechanical safety); Tutorial 3, *Measuring and Controlling Motion*, pp. 2–5 (external motor drivers, common ground and PWM). The tutorial's Bela-specific voltage/pin/API instructions should not be copied directly to the Arduino Mega.

**AI acknowledgement:** ChatGPT (GPT-6.2) assisted with the initial firmware, mock-test preparation and this expanded technical handover, based on the team's V2.0 requirements and project context. The team is responsible for reviewing and understanding the code, verifying hardware assumptions, measuring and calibrating mechanisms, testing the physical system and documenting its actual performance. Retain an accurate record of the AI prompts, outputs and subsequent human changes in accordance with the module's AI policy.
