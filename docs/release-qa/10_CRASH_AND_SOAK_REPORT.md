# Crash and Soak Report

## Crashes/Hangs observed
- Crashes: 0
- Hangs/timeouts: 0
- Unhandled exceptions escaping QA runner: 0 (campaign property)

## Repeated execution evidence
- 10,000 service-level end-to-end assessments executed in full campaign (PASS).
- 100,000 numerical/property pipeline scenarios executed (PASS).
- 100,000 CSV/JSON mutation cases executed (PASS).
- Existing CLI verify and GUI self-test executed.

## Soak status
NOT EXECUTED to requested duration.
- Required: 4h GUI/workflow soak + 4h computational soak (target 8h core).
- Actual: short campaign run (~116s QA runner + unit tests + GUI self-test).

## Resource monitoring
No long-duration memory/handle/CPU growth monitoring was performed. This is a gap.
