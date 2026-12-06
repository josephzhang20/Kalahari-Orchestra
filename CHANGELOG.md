# Changelog

Dates below distinguish engineering milestones from Git upload history. No commit has been backdated.

## 6 December 2026 — Documentation update (draft for review)

- Separate the reported 4 December partial integration from the uncalibrated 2 December V2 design implementation.
- Document the exact legacy Kalimba note-choice workflow and its absence from the partial controller.
- Record removed güiro striker/third-touch scope and unresolved stepper integration.
- Preserve the previous README unchanged as [V2 design reference](docs/v2-design-reference.md).
- Archive exact copies of retained local sketches under their original filenames, with a [SHA256 index](archive/verified/source-index.json).
- Reconstruct the earlier development history with explicit evidence limits. No private transcripts, course PDFs or invented test data are added.
- Add public [validation-status](docs/validation-status.md) and [AI-assistance](docs/AI-assistance.md) records.
- Leave the repository-root Arduino source unchanged. No new compile, upload or hardware test is claimed.

This entry records preparation on 6 December. It is not an assertion that the draft was already committed or pushed.

## Retrospective engineering milestones — not historical Git commits

### 4 December 2026 — Eight-step tests and partial integration

- [guiro_test.ino](archive/verified/guiro_test.ino): any of nine buttons controls the güiro motor at PWM 180.
- [guiromax_suceed.ino](archive/verified/guiromax_suceed.ino): PWM 255 button/motor and potentiometer/LED-count diagnostic.
- [stepsequencer_1st_sucess.ino](archive/verified/stepsequencer_1st_sucess.ino): single-güiro eight-step sequencer with maximum PWM over each active step. Its filename does not mean it was the project's first sequencer or a full-orchestra success.
- [Kalahari_Partial_Test.ino](archive/verified/Kalahari_Partial_Test.ino): three binary eight-step patterns with DC/servo, LCD and two-touch integration; no stepper or melodic page.
- [Kalahari_Partial_Test_Startup.ino](archive/verified/Kalahari_Partial_Test_Startup.ino): adds the static welcome screen and first-Select entry gate.
- Joseph's contemporary report says the partial test went well and explicitly excludes the stepper rail. It does not establish a calibrated final melody or measured combined power/timing.

### 2 December 2026 — Full V2 design implementation and handover

- Three eight-step tracks, seven Kalimba tine indices plus rest, shared transport and prospective non-blocking actuator modules are present in the [root source](Kalahari_Orchestra_V2_0.ino).
- This earlier scope contains six actuators and three touch sensors, including a güiro striker later removed. All actuator groups are disabled by default, with calibration placeholders.
- Source was uploaded in real commit [5e74b5b](https://github.com/josephzhang20/Kalahari-Orchestra/commit/5e74b5bd46edaaeddd39447214843d2a51f33988). This is the source-upload date, not proof of physical commissioning.

### 30 November 2026 — Soldered external-control diagnostics

- Leads were soldered to nine buttons and eight LEDs for enclosure mounting.
- [testsoldering.ino](archive/verified/testsoldering.ino) preserves the local D12 button/D13 LED test: three startup LED blinks, then press-on/release-off response.
- A contemporary temporary test reported an input remaining HIGH. Button orientation and joint quality were considered, but the record does not confirm a diagnosed cause or a complete-array pass. The saved D12/D13 sketch must not be confused with that temporary D2/D3 test.

### 25–27 November 2026 — Multi-pattern LCD prototype and external controls

- The standalone [lcd_test.ino](archive/verified/lcd_test.ino) prints a two-line readiness message; LCD success was reported on 25 November. It uses its historical D40–D45 LCD allocation, not the later D30–D35 mapping.
- [mvp3.ino](archive/verified/mvp3.ino) stores three independent **four-step** patterns and adds LCD feedback, using one physical motor selected by the current pattern.
- Short Select changes mode; long Select changes instrument while editing. These semantics differ from the later V2 and partial versions.
- The executable local constant uses Select D12. Its older header still says D22; the code and the later migration record take precedence.
- Joseph's records describe external-button experiments and a successfully migrated Select button. LCD garbling after removing old wires was reported as resolved by a power cycle; no specific electrical root cause was conclusively established.

### 22 November 2026 — Retained four-step sequencer files

- [mvp1.ino](archive/verified/mvp1.ino): WAITING/EDITING/PLAYING, four-button RAM pattern and timed motor pulses.
- [mvp2.ino](archive/verified/mvp2.ino): four individual LEDs and playhead feedback.
- Their retained local modification timestamps are 22 November; these are file metadata, not Git commit dates or conclusive first implementation dates.

### 15–18 November 2026 — Component-level learning and tests

- Blink and button → built-in LED success were reported on 15 November, using a borrowed Uno. Button → servo success was reported on 18 November after the move to Mega; DRV8833 DC motor enable, direction and PWM exercises followed.
- Mega and a Thunder Tube lid servo were selected on 16 November; this was a design decision and assumed-load calculation, not a measured final power test.
- These are learning/test milestones, not repository commits. The dated record and evidence boundaries are explained in [development history](docs/development-history.md).

### 31 October–12 November 2026 — Concept, acoustic pivot and platform decisions

- The earliest surviving record, 31 October, describes an animal-inspired digital-sound environment. Expressive Snake/Elephant sketches and feedback are documented on 1 November; no completed animal instrument is claimed.
- On 5 November the design pivoted to motor-driven real acoustic instruments. The old animal/electronic-speaker concept was explicitly rejected on 10 November.
- On 9 November a basic button-to-motor learning path and coaching feedback emphasised suitable physical excitation. The Bela-side attempt has no successful-running confirmation in that record.
- CAD/printing was reported in progress on 10 November; Arduino kits were compared on 12 November. These are design/procurement stages, not proof of completed mechanisms or a delivered kit.
- See the [development history](docs/development-history.md#from-the-first-concept-to-the-arduino-platform) for evidence limits and the full component-learning sequence.

## Authentic Kalahari-Orchestra repository history — 2 December 2026, UTC

| Time | Commit | Change |
|---|---|---|
| 21:38:58 | [754c6d7](https://github.com/josephzhang20/Kalahari-Orchestra/commit/754c6d7c14d1648f53c5685aecb37257c169d6a2) | Initial two-line README |
| 21:39:41 | [1e9cfe0](https://github.com/josephzhang20/Kalahari-Orchestra/commit/1e9cfe0a942c391b7fece64c344b3356e93dbdf0) | Initial integration handover text |
| 21:40:31 | [068e5dd](https://github.com/josephzhang20/Kalahari-Orchestra/commit/068e5dd0115ded829014722ae5bade0304d84750) | README cleared |
| 21:41:38 | [326da1b](https://github.com/josephzhang20/Kalahari-Orchestra/commit/326da1b3b6eeb36eba649cf25e5ae68fb1d0951b) | Formatted short handover uploaded |
| 21:43:34 | [5e74b5b](https://github.com/josephzhang20/Kalahari-Orchestra/commit/5e74b5bd46edaaeddd39447214843d2a51f33988) | V2 Arduino source uploaded |
| 22:18:34 | [b5378f4](https://github.com/josephzhang20/Kalahari-Orchestra/commit/b5378f43ddb0dd51a03b5db66c4c69f85ac6c7a0) | Expanded 685-line README uploaded |
| 22:22:22 | [7cd7c37](https://github.com/josephzhang20/Kalahari-Orchestra/commit/7cd7c37ff0bcde7bf851eb2291537111865a7276) | Old short README deleted |
| 22:22:45 | [968c599](https://github.com/josephzhang20/Kalahari-Orchestra/commit/968c59919f97bdc8efe70b52d8ab2619316b47ee) | Expanded README renamed to README.md |

The inspected Kalahari-Orchestra history contains one Arduino source blob and README changes. It does not contain November MVP commits, a calibrated rail implementation or the 4 December partial files before this retrospective archive is introduced.

The eight commits above describe Kalahari-Orchestra only. Earlier project version control is recorded below.

## Earlier private motor-control repository — November 2026

An authenticated GitHub main-history view records three commits: initialization on **20 November**, then a source upload and an `mvp1.ino` update on **22 November**. These are genuine earlier version-control records, distinct from this repository's eight 2 December commits. Calendar dates were verified; no exact commit times are inferred here.

The downloaded current MVP1 has the same executable code as the separately retained local [mvp1.ino](archive/verified/mvp1.ino), with differences in header comments. The local archive remains unchanged. The private README and repository contents are not republished, and no private branch/object audit is claimed. A source upload is evidence of version control, not by itself proof of a successful hardware test; the 22 November playback result is a separate contemporary report.
