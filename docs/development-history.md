# Electronics and software development history

This record was prepared on **6 December 2026** from retained Arduino sketches, their local file metadata, Joseph's dated development records and this repository's Git log. It separates implemented code, reported hardware tests and future integration work. It is a retrospective record, not an attempt to create earlier Git commits.

## From the first concept to the Arduino platform

The earliest available dated project record is **31 October 2026**. This is the beginning of the surviving record, not a claim that no work happened earlier. The sequence below comes from contemporary design artifacts and Joseph's dated development records; concepts and recommendations are kept separate from reported tests.

| Date | Development and result | Evidence boundary |
|---|---|---|
| 31 October | An animal-inspired digital-sound environment linked Elephant, Snake and Cheetah interactions to a central system. Joseph developed Elephant/Snake concepts; Jules developed Cheetah/system concepts. | Sketches and generated references document concepts. They are not prototype photographs or tested mechanisms. |
| 1 November | Snake touch/fan and Elephant trunk-angle/pressure-pad sketches explored expressive gestures and visible feedback. A contemporary collaboration record acknowledges the drawings and suggests more physical output. | This dates an existing design/collaboration record, not an exact drawing-creation or submission time. No completed animal instrument is established. |
| 5 November | The concept pivoted to motor-driven **real acoustic instruments** in a box: güiro scraping, Thunder Tube motion, Kalimba excitation and a possible fourth spring instrument. | The instrument review and purchase discussion establish design intent, not a successful acoustic mechanism or completed purchase. |
| 9 November | The system was reduced to a single button → driver → motor → mechanism → acoustic sound chain for learning. Coaching feedback stressed suitable excitation and meaningful physical interaction. | The Bela-side wiring attempt was not followed by a successful-running report in that record. Coaching recommendations are not completed tests. |
| 10 November | Joseph reported Jules's güiro/Thunder Tube CAD and parts printing, confirmed the acoustic direction and rejected the old animal/electronic-speaker description. Bela pin limits prompted discussion of Arduino. | Printing was in progress. Successful printed mechanisms, motion and sound were not yet established. |
| 12 November | Arduino kits were compared after electronics replanning. Mega I/O headroom suited the expanded controller. | This was a board/kit decision process. No exact ordering or delivery date is inferred. Mega was explicitly selected on 16 November and actual use reported on 18 November. |
| 15 November | Arduino learning began on a borrowed Uno. Blink was reported working at 21:15 and again with a photograph at 21:19; a button-controlled built-in LED was reported working at 22:36. The fourth spring instrument was removed from the intended scope. | These are reported component tests. They are not the later external step LEDs or a completed musical interface. The first actual message is 15 November, despite the chat container's earlier creation date. |
| 16 November | Mega 2560 was confirmed and a servo-controlled Thunder Tube lid added to the intended design. | The requested power calculation used assumed loads; it was not a measured final current budget or a working lid/acoustic test. |
| 18 November | Joseph moved from the reclaimed Uno to the purchased Mega. Button → servo movement/return was reported successful at 20:48. DRV8833 enable, direction and PWM exercises followed; the Stage 4 opening at 23:12 explicitly reports Stages 0–3 successful and requests sequencing. | This supports progressive bench testing before the sequencer. Servo torque, loaded instrument performance and a finished sequencer are not established by these component exercises. |

The original standalone Blink, button-to-built-in-LED, servo-exercise and Stage 3 sketches have not been identified in the surviving inventory. They have not been reconstructed or presented as preserved firmware releases. The original animal direction is historical context; it does not describe the final acoustic build.

## From individual components to a shared controller

| Period | Development step | Engineering progression | Evidence and limit |
|---|---|---|---|
| 15–18 November | Button/LED, servo and DC motor exercises; transition from a borrowed Uno to Mega | Individual input/output tests established button polarity, servo command/return and DRV8833 direction/PWM operation before sequencing | Joseph's dated development records report the component exercises working. The bench-test dates do not come from Kalahari-Orchestra commits; a complete integrated instrument is not claimed. |
| 20–22 November | Earlier private version control | An authenticated main-history view records a 20 November initialization and two MVP1 upload/update commits on 22 November | These are real earlier Git records. Current downloaded MVP1 and the independent local archive have matching executable code; header comments differ. Private repository contents are not republished. |
| 22 November | Four-step MVP1 and subsequent LED feedback | WAITING/EDITING/PLAYING states stored a user pattern and drove timed motor pulses; MVP2 added a visible playhead and step feedback | [MVP1](../archive/verified/mvp1.ino), [MVP2](../archive/verified/mvp2.ino). Pattern playback was reported successful on 22 November. Retained files were saved at 17:03 and 20:02 respectively; file-save times do not establish exact hardware-test times. |
| 25–27 November | Three pattern banks, LCD and external Select | The same four controls could edit independent instrument patterns; the LCD distinguished mode and selected instrument. The prototype still used one physical motor output | [LCD test](../archive/verified/lcd_test.ino), [MVP3](../archive/verified/mvp3.ino), particularly `patterns[3][4]`, `updateLCD()` and the selected-track motor expression. Local file created/saved 25 November and modified 27 November; no simultaneous three-instrument actuation in this source. |
| 30 November | Soldered external-control testing | Nine buttons and eight LEDs received leads; a single-input test and LED self-test reduced a reported non-responsive input to a smaller diagnostic setup | [testsoldering](../archive/verified/testsoldering.ino) preserves the local D12/D13 diagnostic. Serial remaining HIGH was reported in a separate temporary test. No resolved cause or complete-array pass is claimed. |
| 2 December | Expanded V2 design implementation | Eight steps per track, a shared transport, note-choice UI and prospective non-blocking actuator modules were prepared for integration | [Source upload 5e74b5b](https://github.com/josephzhang20/Kalahari-Orchestra/commit/5e74b5bd46edaaeddd39447214843d2a51f33988), [root source](../Kalahari_Orchestra_V2_0.ino). Actuators remain disabled and positional calibration is blank; this upload is not a physical commissioning result. |
| 3–4 December | Panel wiring and focused motor/input/LED tests | Soldered external controls and diagnostic sketches allowed individual functions to be checked before combining them | [guiro_test](../archive/verified/guiro_test.ino), [guiromax_suceed](../archive/verified/guiromax_suceed.ino), [single-güiro eight-step test](../archive/verified/stepsequencer_1st_sucess.ino). The records contain failures, separate checks and a successful delayed motor-start test; the precise electrical root cause was not established. |
| 4 December | Partial multi-track integration and welcome screen | Three independent binary patterns, a shared playhead, LCD/LED feedback, BPM, two touch inputs, güiro DC drive and three servo commands were combined | [Partial source](../archive/verified/Kalahari_Partial_Test.ino), [Startup partial](../archive/verified/Kalahari_Partial_Test_Startup.ino). Joseph reported a successful partial integration test, explicitly excluding the stepper rail. |

### What changed between these snapshots

The first retained MVP stores four binary steps and pulses one DC motor for 200 ms within a 500 ms step. Its button inputs are debounced and its playback uses `millis()`. Earlier teaching examples included blocking timing; the entire learning process should not be described as non-blocking from its first experiment.

MVP2 adds four LEDs showing the stored pattern and current playhead. MVP3 adds `bool patterns[3][4]` and a parallel LCD, with one selected pattern controlling the same motor. Its short Select changes mode and its long Select changes instrument while editing. “Multi-track” at this stage means multiple stored pattern banks, not three physical actuator paths running together.

The surviving local MVP3 file uses **Select D12 at the executable constant**. Its original header still says D22. Joseph's 27 November record reports the external Select migration; a later 30 November handover reconstructed the old D22 mapping. The archive preserves the actual local source without silently correcting its header or replacing it with that reconstruction.

The 2 December V2 source expands the design and changes the interaction model. It includes the melodic Kalimba page, three touch sensors and an additional güiro striker. It is explicitly calibration-gated: five actuator-group flags are false, seven note positions and travel bounds are zero, and servo angle pairs are equal placeholders. The [original handover](v2-design-reference.md) is preserved so those assumptions remain visible.

The 4 December `stepsequencer_1st_sucess` file is a **single-güiro eight-step/max-output test**. Its name does not replace the earlier 22 November successful four-step test, and it does not prove a complete orchestra. The two later partial files combine the current controller functions but omit the güiro striker and all stepper/note-selection control. The Startup variant adds only the static welcome/first-Select gate to the preceding partial implementation.

## Kalimba melody: UI implementation versus physical integration

The root V2 source defines `pattern[KALIMBA][step]` as 0 (rest) or 1–7 (tine index). Pressing an empty time step opens note choice; buttons 1–7 choose a tine, button 8 chooses null, and short Select commits. Existing active notes must be turned off then on to reopen selection. Time-step 8 can hold any note; button 8 means null only on the note-choice subpage. Actual pitch letters are not defined by this code.

The prospective actuator path maps a stored tine index to `NOTE_POS`, prepositions the rail, waits for settling and triggers the plucker. It can skip a late note rather than pause the shared musical clock. The source has no homing switch, measured carriage position or confirmation that the note sounded. Its default calibration does not permit rail movement.

The 4 December Startup partial instead uses `bool pattern[3][8]`. It tests Kalimba plucker timing as a binary event and contains no rail controller or note-choice state. A later merged and physically verified melodic implementation must be supplied before documenting seven-note selection as part of that tested controller.

## What the available test records support

- Individual controls and actuators were checked progressively rather than first powered as a complete orchestra.
- Four-step pattern playback was reported working before the eight-step controller existed.
- The eight-step motor test exposed interaction/integration symptoms that prompted separate button, LED and delayed-start checks. A specific short, brownout, wire or solder defect was not conclusively diagnosed in the surviving record.
- A successful 4 December partial integration was reported with LCD, controls, DC drive and servo commands. It excluded the stepper and does not establish calibrated melody, full mechanical load performance, acoustic-onset accuracy, long-term reliability or measured power compliance.

These are source and user-reported development facts. No hardware tests were repeated during this documentation update.

## Repository history and source preservation

The inspected **Kalahari-Orchestra** repository history starts on 2 December 2026. The initial commit adds only a README; the sole Arduino source appears in 5e74b5b at 21:43:34 UTC. Seven other commits concern README initialization, editing, uploads, deletion or rename. The reviewed `main` head was 968c599 at 22:22:45 UTC. See [the commit table](../CHANGELOG.md#authentic-kalahari-orchestra-repository-history--2-december-2026-utc).

The November and 4 December files were located separately and archived retrospectively on 6 December. [source-index.json](../archive/verified/source-index.json) records original filenames, bytes, SHA256 and local modification timestamps. Copies are unchanged; no invented MVP4/MVP5 version names or earlier Git dates were introduced. Private chat transcripts and course documents are not included in the repository.

Earlier project version control is present in a separate private motor-control repository: its authenticated main-history view records initialization on 20 November and two MVP1 source upload/update commits on 22 November. The current ZIP source was compared with the independent local MVP1 snapshot: executable code matches, while header comments differ. The local archive was not replaced. The private README and source are not copied into this repository. This was an authenticated UI history review plus current-file comparison, not a clone-based review of all private branches or earlier blobs. Thus the eight-commit count above applies only to Kalahari-Orchestra. The [changelog](../CHANGELOG.md#earlier-private-motor-control-repository--november-2026) keeps the two histories distinct.

## Next integration evidence

The outstanding record should identify the actual stepper driver and wiring; publish the merged source; record seven measured tine positions and actual pitches, safe travel bounds and a zero/reference procedure; calibrate servo travel and timing; demonstrate the melodic UI on the device; and measure representative worst-case travel, acoustic timing and combined current. Until that evidence is available, the partial controller test and full V2 design remain distinct snapshots.
