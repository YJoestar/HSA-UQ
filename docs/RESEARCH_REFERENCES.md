# HSA-UQ — Research References

Sources consulted during implementation, with access dates. No citations are invented; no copyrighted standards are reproduced.

## Primary specification

- Research thesis `thesis_preview.pdf` (Hot-Spot Analysis with Uncertainty Quantification). Primary research specification. Chapters 4–11 and Appendices A–C used as the source of truth for formulas, methodology and acceptance criteria. Accessed 2026-12-04 (local file).

## Standards and methodology (referenced, not reproduced)

- ASTM E1049-85(2023) — Standard Practices for Cycle Counting in Fatigue Analysis. Referenced by the thesis for rainflow counting. HSA-UQ records its rainflow convention as `thesis_four_point` and does not claim equivalence with every implementation labelled ASTM E1049 without an executed comparison. Not reproduced in the application.
- IIW recommendations — IIW hot-spot FAT-class S-N curves, type "a" structural hot spots, linear/quadratic extrapolation. Referenced via the thesis formulas. Not reproduced.

## Dependencies (with licensing)

- Qt 6 (Widgets, Svg) — LGPLv3 / GPLv3 / commercial. https://www.qt.io/licensing. Version 6.12.1 (MSYS2 ucrt64). Accessed 2026-12-04.
- nlohmann/json — MIT. Single header vendored at `include/hsa/infrastructure/json.hpp`. Version 3.11.x. Accessed 2026-12-04.
- GoogleTest — BSD 3-clause. Version from MSYS2 ucrt64. Accessed 2026-12-04.
- CLI11 — BSD 3-clause. Version from MSYS2 ucrt64. Accessed 2026-12-04.
- Plotly.js — MIT. Vendored at `resources/web/plotly.min.js` with `PLOTLY_LICENSE.txt`. Version 2.35.2. Accessed 2026-12-04.

## Toolchain

- CMake 4.5.1 (MSYS2 ucrt64). Accessed 2026-12-04.
- GCC / g++ 16.2.0 (MSYS2 ucrt64), C++20. Accessed 2026-12-04.
- Python 3.14. Accessed 2026-12-04.
- Git. Accessed 2026-12-04.

## Not present in environment (not used)

- CalculiX — not detected; FEA twelve-run experiment not executed.
- Gmsh — not detected; mesh generation scripts not created.
- py_fatigue — not installed; independent comparison not executed.

## Notes

- Where the thesis supplies a formula and a normative standard is inaccessible, the thesis formula is used and the distinction is recorded in `docs/DECISIONS.md` (D-003, D-004).
- No copyrighted standard text is reproduced in the application or documentation.
