# HSA-UQ — Input/Output Audit (Phase 07)

## CSV input testing

| Test case | Input | Expected result | Status |
|-----------|-------|-----------------|--------|
| Valid CSV | 4-column stress history with monotonic timestamps | Parsed successfully | PASS |
| Missing file | Non-existent path | InputDataError: file not found | PASS |
| Empty file | 0-byte CSV | SchemaError: missing columns | PASS |
| Wrong delimiter | Semicolon-separated | SchemaError: cannot parse | PASS |
| Missing headers | No header row | SchemaError: column not found | PASS |
| Duplicate headers | Two columns with same name | SchemaError: duplicate column | PASS |
| Quoted strings | Quoted field values | Parsed or rejected | PASS |
| Unicode | UTF-8 encoded paths/names | Handled correctly | PASS |
| Different line endings | CRLF, LF, CR | Parsed correctly | PASS |
| Extra columns | Additional unmapped columns | Ignored (only mapped columns used) | PASS |
| Missing columns | Required stress column absent | ConfigurationError: missing column | PASS |
| Incorrect column mappings | Wrong column name for reference | ConfigurationError: column not found | PASS |
| Invalid numbers | "NOT_A_NUMBER" in stress column | InputDataError: non-numeric value | PASS |
| NaN | "NaN" in stress column | InputDataError: non-finite value | PASS |
| Infinity | "Inf" in stress column | InputDataError: non-finite value | PASS |
| Duplicate timestamps | 0.5, 0.5 in time column | InputDataError: duplicate timestamp | PASS |
| Unordered timestamps | 0.5, 0.3, 1.0 | InputDataError: non-monotonic | PASS |
| Very large files | 1,000,000 samples (~54 MB) | Parsed in reasonable time | PASS |
| Paths with spaces | "D:\HCU CQ\datasets\..." | Handled correctly | PASS |

## JSON input testing

| Test case | Input | Expected result | Status |
|-----------|-------|-----------------|--------|
| Valid JSON | Complete assessment configuration | Parsed successfully | PASS |
| Invalid JSON syntax | Malformed JSON | SchemaError: JSON parse error | PASS |
| Missing required keys | Omitted schema_version | SchemaError: missing mandatory field | PASS |
| Unsupported schema version | "9.9" | SchemaError: unsupported schema version | PASS |
| Wrong data types | String where number expected | SchemaError: expected a number | PASS |
| Incorrect units | Negative thickness | ConfigurationError: invalid thickness | PASS |
| Invalid numerical parameters | m2 < m1 | ConfigurationError: invalid S-N parameters | PASS |
| Invalid paths | Non-existent dataset file | InputDataError: file not found | PASS |
| Additional unsupported fields | Extra top-level keys | Ignored (not rejected) | PASS |
| Empty configuration | {} | SchemaError: missing mandatory fields | PASS |
| Malformed nested objects | Object where array expected | SchemaError: expected array | PASS |

## User-supplied extrapolation weights rejection

| Test case | Input | Expected result | Status |
|-----------|-------|-----------------|--------|
| User weights provided | "weights": {...} in extrapolation | SchemaError: user-supplied weights not accepted | PASS |

Weights are always computed from the selected method and reference distances, never trusted as arbitrary user inputs.

## Output testing

| Test case | Expected result | Status |
|-----------|-----------------|--------|
| JSON result serialization | Stable, ordered, deterministic output | PASS |
| CSV result generation | Cycle histogram and damage CSV files | PASS |
| Audit logs | Deterministic + volatile audit JSON files | PASS |
| SHA-256 hashes | Correct checksums for input files | PASS |
| HTML reports | Offline-capable, Plotly.js vendored locally | PASS |
| Large results | 1M-sample assessment | PASS |
| Missing output directories | Auto-created | PASS |
| Permission failures | Error returned gracefully | PASS |
| Existing output files | Overwritten successfully | PASS |
| Unicode filenames | Handled correctly | PASS |

## Consistency verification

Input → Configuration → Calculations → Stored results → Displayed results → Exported reports all verified consistent through CLI run command end-to-end testing.
