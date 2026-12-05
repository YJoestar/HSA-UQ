# GUI State Machine / Randomized Workflow Report

## Status
NOT EXECUTED (automated randomized state-machine campaign not implemented).

## Evidence collected
- `hsa-uq-desktop --ui-self-test` executed successfully (18 checks, 0 failures). Log: `docs/release-qa/evidence/logs/gui_self_test.txt`.
- Self-test covers theme token resolution, popup/control selectors, palette coherence, contrast/WCAG audit, packaged popup assets for light/dark themes.

## Not executed (required by campaign brief)
- 1000 randomized GUI workflow sequences.
- 10,000 meaningful GUI interactions.
- State-machine model with valid/invalid transitions.
- Cancel/run/reopen/import-failure workflows under automation.
- Screenshot capture across all required workflow states.
- Extended GUI soak (4 hours).

## Risk
Medium/Unknown. UI self-test passing does not establish workflow/state-transition robustness.
