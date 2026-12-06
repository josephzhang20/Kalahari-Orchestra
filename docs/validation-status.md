# Validation status

Record prepared **6 December 2026**. This page separates source inspection, Joseph's contemporary hardware-test reports and tests still required for the complete instrument. No new firmware compilation, upload or hardware measurement was performed during this documentation update.

## Which implementation was reviewed

| Snapshot | Source evidence | Physical-test status |
|---|---|---|
| Four-step MVPs | [MVP1](../archive/verified/mvp1.ino), [MVP2](../archive/verified/mvp2.ino), [MVP3](../archive/verified/mvp3.ino) | Four-step motor playback was reported working on 22 November. LCD testing and external Select migration were reported later in November. MVP3 stores three patterns but drives one selected physical motor. |
| Full V2 design, uploaded 2 December | [Root source](../Kalahari_Orchestra_V2_0.ino) and preserved [original handover](v2-design-reference.md) | The source implements the prospective melodic UI and actuator scheduling, but all actuator enable flags are false and calibration fields remain placeholders. It is not evidence of commissioned rail movement or seven-note playback. |
| Partial integration, 4 December | [Startup partial](../archive/verified/Kalahari_Partial_Test_Startup.ino), preceded by [partial without welcome gate](../archive/verified/Kalahari_Partial_Test.ino) | Closest located source to Joseph's reported successful partial test of controller, LCD, buttons, LEDs, touch controls, servos and DC drive. His report explicitly excludes the stepper rail. This does not certify all loaded mechanical functions or measured performance. |
| Intended complete instrument | No calibrated merged source supplied in the reviewed inventory | Stepper/rail integration, physical melody, full timing and combined power validation remain open. |

## Checks completed in this documentation revision

| Check | Result and limit |
|---|---|
| Static source comparison | Relevant located sketches and the advertised Kalahari-Orchestra history were read. The later partial controller was kept distinct from the legacy V2 design. An authenticated UI review also established three earlier November commits in a private motor-control repository. Its current MVP1 executable code matches the independently located local archive; only comments differ. No private branch/object audit or execution result is inferred from this comparison. |
| Archive identity | Ten retained sketches were copied without changes. [source-index.json](../archive/verified/source-index.json) records their SHA256 and byte counts. “Verified” in the archive means byte identity. |
| Root-source preservation | The repository-root V2 sketch was not edited or replaced. The prior expanded README was preserved byte-for-byte as [V2 design reference](v2-design-reference.md). |
| Interaction audit | Welcome entry, Select/preview, Play/Stop, track memory, BPM, LEDs/LCD and the legacy note-choice workflow were checked against their respective source snapshots. See [the current README](../README.md). |
| Pin allocation audit | The current partial signal table was checked against that source. It does not establish complete as-built wire continuity, component orientation, supply routing or driver pinout. |
| Local documentation checks | Relative document/source links and heading anchors were checked. No native KiCad/Fritzing electrical-rule check, AVR build, new mock-test run or hardware test is claimed. |

The old V2 handover describes host-side mock testing. The reviewed repository does not contain that test suite or its execution output, and those tests were not rerun. A historical statement about mock tests is not interchangeable with an Arduino build or physical test.

## Source-defined behaviour and remaining tests

| Function | What the code establishes | Evidence still required |
|---|---|---|
| Shared sequencing | The partial stores `bool pattern[3][8]`, with one `currentStep`. A start triggers Step 1 immediately; preview runs all eight slots once. | Record a repeatable on-device test of independent pattern retention, rests, previews, full looping, Stop/restart, editing during playback and simultaneous control events. |
| Timing | One step is one beat: `60000 / BPM` ms. The partial recomputes its interval while running; V2 captures the interval at step entry. | Measure observed event/actuator timing at low and high BPM, including a BPM change during a step. Shared software step dispatch does not prove equal acoustic onset. |
| Kalimba notes | Legacy V2 supports tine indices 1–7 plus rest. It prepositions a prospective rail and may skip a late note to preserve the shared clock. The partial has no note page or rail logic. | Identify the actual driver, publish the merged source, calibrate seven positions and actual pitches, define safe bounds and a repeatable reference, and demonstrate physical note selection. |
| Güiro DC drive | The partial commands PWM 255 throughout an active step; adjacent active steps can maintain continuous drive. | Measure loaded speed/current and onset; confirm the mechanism produces the intended sound reliably. Do not substitute the older tempo-linked V2 burst behaviour. |
| Plucker and striker servos | Partial angles and durations are explicitly test values: Kalimba 90→100°/120 ms, Thunder 90→100°/150 ms. | Establish loaded travel, return, torque/current and collision-free timing. Command durations are not measured motion-completion times. |
| Thunder lid | The second touch input toggles two commanded positions; Stop retains the chosen position. | Confirm real open/closed travel, linkage limits, loaded current and the resulting acoustic effect. This is not continuous vibrato control. |
| Stop and startup | Partial Stop turns off DC and commands plucker/striker rest. Servos attach during setup, before leaving welcome. | Check boot/stop movement and supply peaks. Transport Stop and the welcome screen do not disconnect actuator power. |
| User feedback | Partial LEDs show the selected pattern and blinking playhead; LCD shows mode/track, binary activity and BPM. | Capture readable photographs/video of each mode. The legacy V2 union-of-tracks LED display and note page must not be shown as partial-controller behaviour. |

## Wiring and power evidence

The reported supply is a **5 V, 2 A Power Board** and the kit stepper is described as 5 V. The exact stepper driver, stepper phase resistance, assembled supply topology and combined load measurements are not yet established by the reviewed evidence. The legacy V2 ULN2003 interface is a source assumption, not a confirmed fitted driver.

Before stating that the supply is sufficient, record each actual rail separately and include the TT motor, three servos, stepper/driver and logic/auxiliary loads without double counting. Retain starting, loaded running, holding and peak cases. Servo PWM command duty and an eight-step pattern do not directly determine actuator supply current; a held servo or energised stepper can draw current after Stop.

A proposed 25% reserve on a 2 A output leaves a **1.50 A design allocation**. It is an allocation target, not a measurement. Any phase-resistance calculation must be conditional on the actual motor resistance, voltage and driver energisation mode. The remaining allocation cannot be reported as the other components' measured consumption.

The necessary record includes unpowered continuity/polarity checks, actual driver/model and connectors, common ground and positive-rail topology, idle/loaded/startup current, load-rail voltage minima and the measurement instrument's ability to capture transients. No measured combined-current pass, 30-minute endurance result or reproducible final as-built circuit is claimed here.

## Minimum record for the next integration test

| Field | To record |
|---|---|
| Configuration | Date; firmware filename/commit and SHA256; board; driver/motor identities; diagram revision; exact supply topology |
| Interaction case | Pattern for each track; BPM; starting mode; precise control sequence; expected result |
| Mechanical/timing case | Actual positions/angles; nearest/farthest note travel; pluck/return sequence; observed command and acoustic timings |
| Power case | Measurement point; instrument and capture limit; voltage; idle/running/holding/startup current; voltage minimum; simultaneous loads |
| Outcome | Pass, fail or partial; observed result; photograph/video/waveform reference; unresolved limitations; next change |

Preserve failed and partial results alongside successful cases. Update this status when the merged firmware and measured evidence exist, rather than combining capabilities from different historical files.
