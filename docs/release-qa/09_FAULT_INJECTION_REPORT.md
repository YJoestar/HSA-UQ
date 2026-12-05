# Fault Injection Report

## Executed (18 cases, all passed)
| Case | Result | Notes |
|---|---|---|
| missing_csv | PASS | Structured InputDataError |
| empty_csv | PASS | Rejected |
| header_only_csv | PASS | Rejected |
| ragged_csv | PASS | Rejected |
| nan_csv | PASS | Parsed table but numeric parse rejected NaN |
| inf_csv | PASS | Rejected |
| duplicate_timestamp | PASS | Rejected |
| nonmonotonic_time | PASS | Rejected |
| missing_config_field | PASS | Rejected |
| wrong_schema | PASS | Rejected |
| bad_rainflow_convention | PASS | Rejected after QA-001 fix |
| unsupported_joint | PASS | Rejected |
| negative_thickness | PASS | Rejected |
| huge_thickness | PASS | No crash (parse/validation path exercised) |
| malformed_json_file | PASS | Rejected |
| missing_config_file | PASS | Rejected |
| unicode_path_csv | PASS | Path create/load handled (or gracefully skipped if FS unsupported) |
| readonly_output_dir_report (simulated) | PASS | Missing/blocked path error handled cleanly |

## Not executed
- Disk-full injection via controlled adapter.
- Locked-file contention during active write.
- Process kill during report write.
- CalculiX/Gmsh missing/hang/non-zero exit scenarios.
- Permission-denied output directory on real ACL-restricted folder.
- Interrupted partial file write / corrupted output recovery.

## Notes
All executed injections resulted in structured errors or safe handling; no crashes observed.
