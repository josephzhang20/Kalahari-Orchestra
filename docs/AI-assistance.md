# AI assistance and authorship record

Prepared **6 December 2026** for review by Joseph Zhang and Jules Fenaux.

## Assistance recorded

The original V2 handover acknowledges ChatGPT assistance with initial firmware, mock-test preparation and technical documentation based on the team's requirements and project context. That acknowledgement is retained unchanged in [V2 design reference](v2-design-reference.md). Its model label and mock-test description are historical claims in that handover; this documentation audit did not independently establish the model identity or rerun those tests.

The 6 December revision used Codex to:

- Read and compare retained sketches, source-defined pin maps and interaction logic.
- Inspect available Git history and distinguish real commits from retrospectively documented engineering milestones.
- Compare file hashes, retain original source snapshots and preserve the previous README.
- Draft the current README, changelog, development history and validation-status documentation.
- Identify gaps between the legacy melodic design, the reported partial integration test and the intended complete instrument.

No project firmware was generated, modified, compiled or uploaded by this documentation revision. Archive copies retain the original located bytes and filenames. No hardware tests or measurements were performed by the audit, and no historical commits, successful test results or prototype photographs were fabricated.

## Human work and review

Joseph's contemporary development records document learning, physical wiring, component-level tests, control/LED soldering, firmware use and integration/debugging. Jules's mechanical design contribution is recorded in the [development history](development-history.md). This assistance record does not assign each original firmware line to a particular author or tool where that provenance is unavailable.

The team remains responsible for understanding and reviewing submitted code and documentation, confirming the actual wiring and component identities, calibrating the mechanisms, collecting reliable measurements and reporting the achieved implementation accurately. In particular, the legacy note-selection and rail scheduling code must not be presented as a tested function of the later partial controller.

Joseph and Jules should review this declaration against the actual tools used and retain relevant prompts, outputs and subsequent human changes in their own project record. Private chats and course documents are not reproduced in this public repository. This record supports an accurate submission declaration; it does not assert that an assessor has approved the work or that every module requirement has been met.

See [validation status](validation-status.md) for completed checks and outstanding engineering evidence.
