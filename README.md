# Kalahari Orchestra V2.0 — integration handover
2 December 2026 | Arduino Mega 2560 (ELEGOO compatible)

## Build / safe first run
Open `Kalahari_Orchestra_V2_0.ino` in Arduino IDE, select Arduino Mega or Mega 2560 / ATmega2560, select the port, Verify, then Upload. Libraries: Arduino LiquidCrystal and Servo (install official libraries via Library Manager if missing). Serial Monitor: 115200 baud. No third-party stepper library required. All five motor-group enable flags default to false (six actuators total), so the interface can be exercised with motor power disconnected. The sketch was host-compiled and exercised using mock Arduino/LCD/Servo interfaces; it has NOT been compiled with the AVR board toolchain or tested on physical hardware.

## Behaviour
- Power/reset of Mega: welcome screen, empty patterns. LCD1602 scrolls long welcome messages; the power board switch must also start/reset the Mega to guarantee the welcome state. Separate motor supply switching does not reset the Mega.
- Short S: Welcome → Kalimba → Guiro → ThunderTube → Kalimba. Each track stores its own 8 steps in RAM, lost on reset.
- Step buttons toggle on/off. For Kalimba, activating a step opens Choose note; buttons 1–7 select physical tine indices, button 8 is null (rest). S commits and returns; leaving with no note selected cancels activation. To change an existing note, turn the step off then on. LEDs indicate active steps or selected note; null is shown by LED 8. Note indices are not assumed to be C–B.
- Hold S for 800 ms: preview the selected track for one 8-step cycle; another long press stops, short S stops and advances. No double event on release. Preview only from Edit.
- Play TTP223: first touch starts full 8-step loop; second stops. If on Choose note, commits current selection before playing. During full playback editing is locked. The independent lid and striker effects still work; lid holds its last position on stop, striker follows touch even when transport is stopped. Release striker touch to stop it. Hardware power switch is the actual power cut-off.
- Lid TTP223 toggles lid open/closed on rising edge. Start open if enabled. Striker TTP223 runs the DC striker while held, stops on release. All touch modules assumed direct, active-HIGH, non-latching mode; verify modules.
- Pot A0: 40–120 BPM, one step per beat. Tempo update takes effect at the next beat; DC PWM is tempo-linked. A standard positional servo moves at its inherent speed; the code changes event cadence, not servo shaft speed. Stepper speed and servo dwell remain calibrated. The eight LEDs show the active track or union of tracks in playback, with the playhead blinking.

## Pin map (matches source exactly)
| Function | Mega pin |
|---|---|
| Select | D2 |
| Step 1–8 | D3–D10, in order |
| LED 1–8 | D41–D48, in order |
| TTP223 Play / Stop | D22 |
| TTP223 Lid | D23 |
| TTP223 Guiro striker | D24 |
| BPM pot wiper | A0 |
| Guiro scraper DRV8833 AIN1 / AIN2 | D11 (PWM) / D25 |
| Guiro striker DRV8833 BIN1 / BIN2 | D12 (PWM) / D26 |
| Kalimba plucker servo signal | D27 |
| ThunderTube spring strike servo signal | D28 |
| ThunderTube lid servo signal | D29 |
| LCD RS / E / D4 / D5 / D6 / D7 | D30 / D31 / D32 / D33 / D34 / D35 |
| Stepper ULN2003 IN1 / IN2 / IN3 / IN4 | D36 / D37 / D38 / D39 |

LCD RW to GND; LCD VO needs separate contrast adjustment, e.g. a second trimmer. LCD labels D4–D7 are LCD terminals, not Mega D4–D7. Buttons connect to common GND, not 5 V; LEDs each require a series resistor (e.g. 330–470 ohms). Motor power is not provided by a GPIO or the Mega onboard regulator. Use the rated motor driver and power supply; establish common ground. Check driver enable and pull-down arrangements to keep outputs off through MCU reset. Prevent back-feeding between USB and external 5 V supplies. The course Lecture 3 specifies 5 V / 2 A by default; measure total peak/stall demand before simultaneous operation and consult tutors if exceeding this. Do not increase supply rating without approval. Mechanical hazards: keep fingers clear, test unloaded first, and disconnect power immediately if jammed.

## Mechanical calibration (required before setting flags true)
1. Confirm stepper model and driver. This sketch assumes a 5-wire unipolar stepper (e.g. 28BYJ-48) and ULN2003, with a non-blocking half-step sequence. If the actual motor/driver differs (e.g. STEP/DIR), replace the rail module, not the UI. Verify coil order and direction. No endstop is assumed: manually set the carriage at a reproducible zero before EVERY reset/power-up. Measure seven unique absolute half-step positions and safe travel bounds; never command motion until these are validated. Keep the carriage from drifting, including when coil power is off; missed steps invalidate position. A homing switch is recommended for repeatable operation if feasible. Set RAIL_STEP_US to a reliable rate under load and RAIL_SETTLE_MS appropriately; HOLD_RAIL_COILS defaults true, which consumes holding current. Confirm no overheating and power budget. Do not set false if the mechanism can drift.
2. Confirm all servo rest/strike/open/closed angles, stroke and return times with linkages disconnected initially; avoid mechanical end stops. The Servo library commands angle, not angular speed. Set ENABLE_KALIMBA, ENABLE_THUNDER_HIT, ENABLE_LID only after calibration. Blank or identical angle pairs are rejected; blank or duplicate rail positions are rejected.
3. Guiro scraper: test direction, PWM limits and burst duration. The code assumes the crank/rotary mechanism can run in one direction without driving into a hard stop. Reverse motor leads with power disconnected if needed. If exact single-stroke position or reciprocation is required, replace startScrape/stopScrape with the teammate's mechanism controller (possibly feedback). Set ENABLE_SCRAPER only after testing.
4. Guiro striker: verify continuous rotation produces repeated strikes and is safe at the chosen duty; otherwise replace serviceManual with the real mechanism controller. Enable only after testing. Release stops the command; physical coast-down can occur.
5. Validate mechanical tempo. The rail prepositions to the first active tine before beat 1, then toward upcoming notes between hits/rests. All tracks share a clock; if rail cannot reach and finish a strike within the beat the code skips the late note and logs it. This protects timing but can omit sounds. Reduce BPM_MAX or optimise the transmission. Mechanical onset offsets are not yet calibrated. The timed DC bursts also do not guarantee one exact revolution per step. Verify with consecutive far-apart notes and simultaneous hits.
6. Test each actuator individually, then combined at low BPM. Check actual current, supply voltage, missed steps, mechanical clearance, sensor polarity, audible alignment and reliable stop. Use the physical power switch if any movement is unsafe.

## Source organisation
1 pin map; 2 calibration; 3 debounced input; 4 state/patterns; 5 actuator controllers; 6 common musical transport; 7 interaction; 8 LCD/LED; 9 setup/loop. For handover, teammate can fill calibration and replace the actuator functions without changing the user interface.

AI credit: initial firmware and mock tests generated with ChatGPT (GPT-6.2), prompted with the team's V2.0 interaction description, prior MVP3 assumptions, render and mechanical/video evidence. Physical dimensions, angles, motion limits, timing and electrical safety remain team verification tasks. Retain accurate AI attribution and review all code under Gizmo handbook section 11.
