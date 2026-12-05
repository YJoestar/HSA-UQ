# Regression Results

## Baseline (before fixes)
- `build/Release/bin/hsa-uq-tests.exe`: 52/52 passed.
- `hsa-uq-cli verify`: AV1-AV10, X1-X2 passed (12 passed, 0 failed, 0 not run).

## After fixes
- `build/Release/bin/hsa-uq-tests.exe` (with TMP/TEMP redirected to writable D: path due C: full): **54/54 passed**.
- New regression tests:
  - `Rainflow.EmptySamplesProduceNoCycles`
  - `ConfigurationJson.RejectsUnknownRainflowConvention`
- `hsa-uq-cli verify`: 12 passed, 0 failed, 0 not run.
- `hsa-uq-desktop --ui-self-test`: 18 checks, 0 failures.
- QA smoke: 11,722 generated, 0 failed, 1,271,961 assertions.
- QA full: 210,022 generated, 0 failed, 16,852,640 assertions.

## Notes
- One integration test initially appeared to fail when temp dir defaulted to full C: drive (`Failed while writing HTML report`). Re-running with writable TMP/TEMP passed; treated as environment/storage issue, not product regression.
