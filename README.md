# Kalahari Orchestra

An eight-step controller for three physical acoustic instruments: kalimba, güiro and Thunder Tube. Joseph Zhang and Jules Fenaux developed the project for DE2 Physical Computing at Imperial College London.

## Current source and integration status

Documentation updated **6 December 2026**. This update records the available evidence; it does not introduce a new firmware release or backdate development commits.

| Source | What it implements | Evidence boundary |
|---|---|---|
| [4 December Startup partial](archive/verified/Kalahari_Partial_Test_Startup.ino) | Three independent **binary** eight-step patterns; one shared playhead; LCD, LEDs, BPM control, two touch inputs, one DC motor and three servos | Closest located source to Joseph's reported successful partial integration test. The test explicitly excluded the stepper rail. |
| [Repository-root V2 source](Kalahari_Orchestra_V2_0.ino) | Seven Kalimba tine indices plus rest, note-selection UI, rail scheduling and the earlier six-actuator/three-touch design | **Legacy design implementation.** All actuator enable flags are false; rail positions, travel limits and servo angles remain uncalibrated placeholders. It has not been replaced by the partial source. |
| Intended complete instrument | Melodic Kalimba carriage and plucker combined with the current controller, güiro scraper and Thunder Tube | A calibrated merged source and its combined hardware test record have not been supplied. Do not infer completion by combining the two files. |

The **güiro striker and its third touch sensor were removed** from the later partial configuration. They remain described in the old V2 code and handover for historical reference only. The current intended scope is three instruments, one güiro DC motor, three servos, two touch inputs, and a separately integrated Kalimba stepper.

The original expanded V2 README is preserved unchanged in [docs/v2-design-reference.md](docs/v2-design-reference.md). Its six-actuator/three-touch description, presumed ULN2003 rail driver, tempo-linked DC bursts and calibration defaults must not be read as a verified description of the later physical build.

## Using the latest located partial controller

The behaviour below comes from the [Startup partial source](archive/verified/Kalahari_Partial_Test_Startup.ino), rather than the legacy V2 handover.

1. On reset, the LCD shows `KALAHARI / ORCHESTRA`. The first Select press enters the Kalimba editor without switching tracks.
2. A short Select press cycles Kalimba → Guiro → Thunder. Each track retains its eight on/off steps in RAM while tracks are switched.
3. The eight step buttons toggle the selected track's pattern. In this partial version, **Kalimba steps are binary; there is no note-selection page or rail control**.
4. Holding Select for 800 ms starts or restarts a one-cycle preview of the selected track. The preview includes all eight step slots and then stops.
5. Touch Play/Stop from a stopped state to loop all three patterns. Touching it during either full playback or preview stops playback. A new start begins at Step 1.
6. The potentiometer adjusts 40–120 BPM. One step is defined as one beat: `T_step = 60000 / BPM` milliseconds.
7. The other touch input toggles the Thunder Tube lid between two commanded positions. It retains the chosen position when the transport stops; it is not continuous vibrato.

The partial source permits step edits and track switching while playing. Its LEDs show the selected track with an inverted blinking playhead; its LCD shows mode, track, binary pattern and BPM. These details differ from the legacy V2 editor lock and union-of-tracks LED display. Patterns are volatile and reset to empty; no EEPROM save is implemented.

## Melodic Kalimba workflow in the legacy V2 design

This workflow is implemented in the root source's UI logic, but is **not present in the tested partial controller** and is not evidence of calibrated physical note selection.

1. With transport stopped, select Kalimba and press an empty time-step button.
2. The LCD enters `Choose note S#`. The same eight buttons now select tine indices **1–7**, or **null/rest with button 8**.
3. Short Select commits that choice and returns to the same Kalimba editor. Leaving without choosing a note commits rest.
4. To change an existing active step's note, turn the step off, then on again to reopen note choice.

All eight time-step positions can contain any of the seven notes or a rest. Only button 8 **on the note-choice page** means null; time-step 8 is not permanently a rest. Tine indices are not verified C–D–E–F–G–A–B pitch names. The editor displays binary activity, while the note-choice LED indicates the pending tine/rest selection.

Relevant functions: `stepPressed()`, `finishNote()`, `shortSelect()`, `serviceDisplay()` and `serviceLEDs()` in [the V2 source](Kalahari_Orchestra_V2_0.ino). The prospective rail uses `NOTE_POS`, `serviceRail()`, `prepositionNext()` and `serviceTransport()`. Those controllers require the actual driver, seven measured positions, safe travel bounds, a repeatable zero and calibrated plucker parameters. No homing switch or measured position feedback is implemented.

## Current partial pin allocation

| Function | Mega pin(s) |
|---|---|
| Select | D2 |
| Step buttons 1–8 | D3–D10 |
| LEDs 1–8 | D41–D48 |
| Play/Stop touch output | D22 |
| Thunder Tube lid touch output | D23 |
| BPM potentiometer wiper | A0 |
| Güiro DC driver inputs | D11 (PWM), D25 |
| Kalimba plucking servo | D27 |
| Thunder Tube striking servo | D28 |
| Thunder Tube lid servo | D29 |
| LCD RS / E / D4 / D5 / D6 / D7 | D30 / D31 / D32 / D33 / D34 / D35 |

Mechanical buttons use `INPUT_PULLUP` and read LOW when pressed; touch inputs are read active HIGH. The table is a **source-defined signal allocation**, not a complete as-built wiring schematic. The partial file has no stepper pins. D36–D39 and a ULN2003 appear only as assumptions in the legacy V2 rail implementation; confirm the actual driver before documenting a final rail circuit.

Actuators require appropriate driver/supply connections and common signal ground. The user has confirmed a 5 V, 2 A Power Board supply; measured combined current, starting peaks, exact logic/actuator rail topology and the actual stepper driver remain to be documented. Do not use a GPIO to supply a motor or join independent positive supply rails on the basis of this pin table.

## Build and verification

The sources target Arduino Mega 2560 and use the Arduino `Servo` and `LiquidCrystal` libraries where included. The archive keeps sketches flat for browsing. For Arduino IDE, copy each chosen `.ino` into its own same-named folder (for example, `mvp1/mvp1.ino`), select the Mega/ATmega2560 board and verify the chosen file. The archive preserves the original filenames and bytes.

No AVR compilation or new hardware test was performed during this documentation update. The old V2 handover reports host-side mock testing; the repository does not contain that test suite or its results. Joseph's 4 December report supports a successful **partial** integration test, not a calibrated seven-note rail, measured acoustic synchronisation or complete power validation. Servo angles in the partial sketch are explicitly labelled test values.

Outstanding evidence for a complete integration:

- The actual stepper driver model, coil/driver wiring and merged source.
- Seven measured tine positions and actual pitch labels, travel bounds and a repeatable zero/reference procedure.
- Calibrated servo angles/timings and reliable carriage/pluck timing across distant consecutive notes.
- On-device confirmation of note-choice UI and physical note playback.
- Combined current and supply-voltage measurements during representative simultaneous operation.

## Development records

- [Development history](docs/development-history.md): first concepts → acoustic pivot → Arduino component tests → four-step sequencing → LEDs/LCD/multi-pattern storage → eight-step controller → partial integration.
- [Changelog](CHANGELOG.md): authentic Git history and separately identified retrospective milestones.
- [Validation status](docs/validation-status.md): inspected code, reported physical tests and remaining measurements.
- [AI assistance record](docs/AI-assistance.md): tool contributions and human review responsibilities.
- [Original local source archive](archive/verified/README.md) and [hash index](archive/verified/source-index.json): unchanged copies for comparison. “Verified” here means byte identity, not hardware certification.
- [Legacy V2 design handover](docs/v2-design-reference.md): the original README, preserved as historical context.

Kalahari-Orchestra's own Git history begins on 2 December. Earlier version control also exists: an authenticated view of a private motor-control repository shows initialization on 20 November and two MVP1 source upload/update commits on 22 November. Its current MVP1 executable code matches the independently retained local snapshot; header comments differ. The private repository's contents are not republished here. Earlier engineering milestones also use retained source files, file metadata and Joseph's dated development records; they are not fabricated commits. Private chat transcripts and course PDFs are excluded.

## AI assistance

The original V2 handover records ChatGPT assistance with firmware and documentation. This 6 December source audit and documentation draft used Codex to compare files, inspect Git history and organise evidence. No project source code was generated or modified in this documentation revision. Joseph and Jules remain responsible for reviewing the code, completing calibration and measurements, and accurately reporting the submitted work. See the [full assistance record](docs/AI-assistance.md).
