# Retained local source archive

These files are exact byte copies of the located project sketches, prepared for review on **6 December 2026**. Their original sketch filenames are retained. The archive is flat for browsing; to open a file in Arduino IDE, copy it into a same-named sketch folder (for example, `mvp1/mvp1.ino`). The [source index](source-index.json) records SHA256, original local modification time and byte count.

“Verified” means the copy was compared byte-for-byte with its located source. It does **not** mean that every source was compiled, uploaded or certified on hardware during this archive update.

| Sketch | Function and limitation |
|---|---|
| [mvp1](mvp1.ino) | Four-step, single-motor sequencer with serial feedback |
| [mvp2](mvp2.ino) | Adds four individual LEDs/playhead feedback |
| [lcd_test](lcd_test.ino) | Standalone LCD readiness test on historical D40–D45; reported working on 25 November |
| [testsoldering](testsoldering.ino) | Local D12 input/D13 LED diagnostic with three startup blinks; does not establish a resolved soldering fault or a full-array pass |
| [mvp3](mvp3.ino) | Three independent four-step RAM patterns and LCD; one selected physical motor. Executable Select pin is D12 despite older D22 header. |
| [guiro_test](guiro_test.ino) | Nine-button güiro motor diagnostic at PWM 180 |
| [guiromax_suceed](guiromax_suceed.ino) | PWM 255 motor/button and potentiometer/LED-count diagnostic |
| [stepsequencer_1st_sucess](stepsequencer_1st_sucess.ino) | Single-güiro eight-step/max-output sequencer, not the first-ever project sequencer or complete orchestra |
| [Kalahari_Partial_Test](Kalahari_Partial_Test.ino) | Three binary eight-step patterns, DC/three servos/two touch/LCD; no stepper |
| [Kalahari_Partial_Test_Startup](Kalahari_Partial_Test_Startup.ino) | Adds static welcome screen/first-Select entry; closest located source to the reported 4 December partial test |

No sketch was given a newly invented release name. Local timestamps are metadata, not reconstructed Git commit dates. The root V2 source remains a separate historical design implementation; see the [main README](../../README.md).
