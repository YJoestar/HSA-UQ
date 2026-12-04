# HSA-UQ — Engineering Decisions Log

Records important technical, mathematical and architectural decisions, assumptions,
disagreements with the thesis, evidence and justifications. Updated as decisions are made.

Format: decision ID, date, decision, rationale, consequences, related files.

---

## D-001 — C++20 Result<T, Error> instead of std::expected

**Date:** 2026-12-04  
**Decision:** Implement a C++20-compatible `Result<T, Error>` abstraction (`include/hsa/result.hpp`) rather than `std::expected` (a C++23 facility).  
**Rationale:** The thesis implementation sketch uses `std::expected`, but the project targets C++20 and the installed toolchain is g++ 16.2 (partial C++23). A clean in-tree abstraction avoids mixed standards and a new dependency.  
**Consequences:** All domain functions that can fail return `Result<T, Error>`. GUI/clients must check `.ok()` before `.value()`. No exceptions are used for control flow in the domain layer.  
**Files:** `include/hsa/result.hpp`, `include/hsa/error.hpp`

---

## D-002 — Layered architecture with inward dependency direction

**Date:** 2026-12-04  
**Decision:** Three layers: Presentation (GUI/CLI) → Application (orchestration) → Domain (math, no Qt) → Infrastructure (JSON, CSV, hashing, logging, reporting). Domain depends only on the standard library and nlohmann/json.  
**Rationale:** Keeps GUI separate from engineering calculations; enables independent testing of math; matches the thesis Chapter 11 layering.  
**Consequences:** `hsa_core` static library contains everything except Qt; GUI links `hsa_core` + Qt6::Widgets + Qt6::Svg.  
**Files:** `CMakeLists.txt`, `include/hsa/`, `src/domain/`, `src/gui/`

---

## D-003 — Primary rainflow convention is the thesis four-point procedure

**Date:** 2026-12-04  
**Decision:** Implement and ship the four-point rainflow procedure explicitly specified by the thesis (Chapter 5, Appendix A). Record it as `thesis_four_point`. Do not claim equivalence with ASTM E1049 or Amzallag four-point without an executed comparison.  
**Rationale:** The thesis describes its algorithm as ASTM E1049 four-point, but py_fatigue distinguishes ASTM E1049 from four-point Amzallag (1994). An independent investigation found no basis to claim normative equivalence.  
**Consequences:** The GUI and CLI report `RainflowConvention::ThesisFourPoint`. A secondary `ConsecutiveHalfCycles` convention is available but not the default. The report explicitly states HSA-UQ does not claim equivalence with every implementation labelled ASTM E1049 or Amzallag four-point.  
**Files:** `include/hsa/rainflow.hpp`, `src/domain/rainflow.cpp`, `src/reporting/report.cpp`

---

## D-004 — Exact rational extrapolation coefficients, separate from rounded display

**Date:** 2026-12-04  
**Decision:** Compute IIW weights from exact rationals (linear: 5/3, −2/3; quadratic: 63/25, −56/25, 18/25). Store `normative_display` (rounded IIW display values) separately and never use them in computation. Validate weights sum to 1 within 1e-12.  
**Rationale:** Thesis §5.1–5.2 forbids using rounded display values as computational coefficients.  
**Consequences:** `ExtrapolationWeights` carries both `weights` (computation) and `normative_display` (display). Tests AV3/AV4 verify the sum-to-one invariant.  
**Files:** `include/hsa/extrapolation.hpp`, `src/domain/extrapolation.cpp`

---

## D-005 — S-N knee stress ΔσD via NC/Nknee relationship

**Date:** 2026-12-04  
**Decision:** Define knee stress ΔσD = FAT · (NC / Nknee)^(1/m1) with NC = 2×10^6, so N(ΔσD) = Nknee. Cut-off ΔσL = ΔσD · (Nknee/Ncut)^(1/m2) so N(ΔσL) = Ncut.  
**Rationale:** Implements thesis Equations 5.20 and 5.22; makes C1 = FAT^m1 · NC and C2 = ΔσD^m2 · Nknee consistent.  
**Consequences:** `SNCurve::kneeStressMpa()` and `cutOffStressMpa()` are derived, not hardcoded. AV6 (N(FAT)=2e6) and AV7 (knee continuity) pass.  
**Files:** `include/hsa/sn_curve.hpp`, `src/domain/sn_curve.cpp`

---

## D-006 — Thickness correction applied after extrapolation, before S-N

**Date:** 2026-12-04  
**Decision:** Apply σ_HS,corr = σ_HS · (tref/t)^nt to the extrapolated hot-spot history after extrapolation and before rainflow/S-N; only when t > tref. Record corrected and uncorrected stresses.  
**Rationale:** Matches the documented pipeline order in the thesis and report methodology.  
**Consequences:** `PipelineResult` carries both `hot_spot_uncorrected_mpa` and `hot_spot_corrected_mpa` plus `thickness_factor`. AV10 (identity at t=tref) passes.  
**Files:** `include/hsa/thickness.hpp`, `src/domain/thickness.cpp`, `include/hsa/pipeline.hpp`

---

## D-007 — Criticality flag D ≥ 1 is a design index, not a physical failure threshold

**Date:** 2026-12-04  
**Decision:** Flag criticality when total Miner damage D ≥ 1, but explicitly state D = 1 is a codified design index, not a universal physical failure threshold.  
**Rationale:** Thesis §5.7 prohibits describing D = 1 as a universal physical failure threshold.  
**Consequences:** The report and GUI show a clear "Not a universal physical failure threshold" note next to the criticality flag.  
**Files:** `src/reporting/report.cpp`, `src/gui/pages.cpp`

---

## D-008 — Robustness sampled damage is not a rigorous interval bound

**Date:** 2026-12-04  
**Decision:** Distinguish (1) extrapolation interval robustness (exact corner bounds), (2) sampled downstream damage sensitivity (full non-smooth pipeline), and (3) physical uncertainty (not implemented).  
**Rationale:** Thesis §5.8: interval bounds are not rigorous bounds through the non-smooth rainflow operator.  
**Consequences:** `RobustnessResult` carries `stress_containment_ok`, `damage_containment_ok`, and warnings. The report labels sampled damage as a deterministic sensitivity range, not a physical uncertainty interval.  
**Files:** `include/hsa/robustness.hpp`, `src/domain/robustness.cpp`

---

## D-009 — DataOrigin labels prevent misrepresenting synthetic as FEA/experimental

**Date:** 2026-12-04  
**Decision:** Every dataset, mesh level and figure carries a `DataOrigin` (Analytical / Synthetic / CalculixFea / IndependentBenchmark / Experimental). Synthetic demonstration data are visibly labelled and never presented as FEA or experimental evidence.  
**Rationale:** Master prompt §8 and §9 forbid presenting synthetic results as FEA/experimental; no fabricated solver results.  
**Consequences:** The report shows a provenance tag on each figure and a warning note. Mesh study records `feaExecuted=false` unless a real solver ran.  
**Files:** `include/hsa/configuration.hpp`, `src/reporting/report.cpp`

---

## D-010 — Qt 6 Widgets, no Qt Charts, no Qt Graphs

**Date:** 2026-12-04  
**Decision:** Use Qt 6 Widgets + Svg for the desktop GUI; avoid deprecated Qt Charts; avoid Qt Graphs unless GPLv3 consequences are assessed. Use vendored Plotly.js for offline charts.  
**Rationale:** Master prompt §7 recommends Qt 6 Widgets, deprecated Qt Charts avoidance, and no browser-engine embedding. LGPL-compatible dynamic deployment preferred.  
**Consequences:** GUI links `Qt6::Widgets` and `Qt6::Svg` only. Charts are generated as Plotly.js HTML, not native Qt charts.  
**Files:** `CMakeLists.txt`, `src/gui/`, `resources/web/plotly.min.js`

---

## D-011 — Dependencies sourced from MSYS2 ucrt64, not vendored (except JSON, Plotly)

**Date:** 2026-12-04  
**Decision:** CLI11, GoogleTest, Qt 6 are consumed from the MSYS2 ucrt64 toolchain. nlohmann/json and Plotly.js are vendored under `include/hsa/infrastructure/json.hpp` and `resources/web/plotly.min.js`.  
**Rationale:** The installed environment provides these packages; vendoring only the header-only JSON and the offline plotting library keeps the tree lean while guaranteeing offline reports.  
**Consequences:** A clean build requires the MSYS2 packages listed in README.md. `docs/REPRODUCIBILITY.md` pins versions.  
**Files:** `CMakeLists.txt`, `CMakePresets.json`

---

## D-012 — No Committing secrets; no force-push; push to origin/main only

**Date:** 2026-12-04  
**Decision:** Never commit credentials, tokens or build artifacts. Use `.gitignore` to exclude `/build/`, `*.exe`, `*.dll`, etc. Push only to `origin/main`, never force-push.  
**Rationale:** Security and reproducible history.  
**Consequences:** `.gitignore` excludes build directories and binaries; the `build/` directory is local only.  
**Files:** `.gitignore`
