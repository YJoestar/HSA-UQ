# HSA-UQ — Bug Register

All findings from the comprehensive audit. Severity classification:
- P0: Data loss, incorrect engineering calculations, major security problem
- P1: Application crash, core workflow broken, serious correctness defect
- P2: Important functionality/usability defect
- P3: Maintainability, minor performance, or cosmetic issue

| ID | Component | Description | Sev | Status | Fix |
|----|-----------|-------------|-----|--------|-----|
| BUG-001 | `src/reporting/report.cpp` | Dead code: `arrayOf`, `stringArrayOf`, `findMeshComparison` defined but unused | P3 | Fixed | Removed unused functions |
| BUG-002 | `src/gui/pages.cpp` | Dead code: `htmlEscape`, `originKind`, `originLabel` defined but unused | P3 | Fixed | Removed unused functions |
| BUG-003 | `src/gui/project_model.cpp:589` | Ignored `[[nodiscard]]` return value of `extractResource` for PLOTLY_LICENSE.txt | P2 | Fixed | Wrapped call in non-fatal check |
| BUG-004 | `CMakePresets.json` | No `CMAKE_EXPORT_COMPILE_COMMANDS`; no static-analysis tooling support | P3 | Fixed | Added compile_commands export, `.clang-tidy` |
| BUG-005 | `CMakeLists.txt` | Only `-Wall -Wextra -Wpedantic`; no stricter warnings on domain library | P3 | Fixed | Added `-Wshadow -Wnon-virtual-dtor -Wconversion -Wsign-conversion` to `hsa_core` |
| BUG-006 | `HSA-UQ/` | Duplicate, divergent source tree (unbuilt, different class names) | P3 | Documented | Already gitignored (`/HSA-UQ/`); retained locally |
| BUG-007 | `.gitignore` | Trailing UTF-16-encoded garbage lines at end of file | P3 | Not fixed | Cosmetic; does not affect function |
| BUG-008 | Sanitizer toolchain | AddressSanitizer / UBSan runtime libraries (`-lasan`, `-lubsan`) not installed on MinGW | P3 | Not fixed | Documented limitation; sanitizer builds cannot link |
| BUG-009 | `docs/audit/` | No audit documentation existed prior to this effort | P3 | Fixed | Created BASELINE, INVENTORY, RESULTS, and all audit reports |

No P0 or P1 defects were found. The numerical core (extrapolation, rainflow, S-N, thickness, Miner damage), input validation, error model, GUI theme/dropdown system, and test suite were verified correct.
