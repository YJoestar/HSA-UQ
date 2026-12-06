# README and Asset Audit — HSA-UQ

**Repository:** https://github.com/YJoestar/HSA-UQ  
**Default branch:** `main`  
**Commit inspected:** `f507a96` ("fix: resolve FEA viewer crashes and UI thread blocking")  
**Date of inspection:** 2026-12-06  
**Working copy:** read-only local clone at `D:\HCU CQ` (original GitHub repository left untouched)

---

## 1. Repository state summary

HSA-UQ (Hot-Spot Analysis with Uncertainty Quantification) is a C++20 scientific-engineering
application for numerical sensitivity and methodological robustness in finite-element-based
structural hot-spot stress fatigue assessment of welded structures.

**Verified technology stack (from CMakeLists.txt and source):**
- C++20, CMake 3.21+, Qt 6 (Widgets/Svg/OpenGL/Concurrent), CLI11, nlohmann/json, GoogleTest
- Build targets: `hsa_core` (static library), `hsa-uq-cli`, `hsa-uq-desktop`, unit + QA targets
- External tools: Gmsh (mesher), CalculiX `ccx_i8` (solver) — orchestrated, not embedded

**Verified implementation (cross-checked against source):**
- IIW linear extrapolation: exact weights `5/3`, `-2/3` (`src/domain/extrapolation.cpp`)
- IIW quadratic extrapolation: exact weights `63/25`, `-56/25`, `18/25` (same file)
- `thesis_four_point` rainflow convention (`src/domain/rainflow.cpp`)
- IIW FAT-class S-N curve, CA/VA branches, knee and cut-off (`src/domain/sn_curve.cpp`)
- Thickness correction `(tref/t)^nt` only when `t > tref` (`src/domain/thickness.cpp`)
- Palmgren–Miner damage `D = Σ n_i/N_i` (`src/domain/damage.cpp`)
- Reference-distance robustness / deterministic sensitivity (`src/domain/robustness.cpp`)
- Qt 6 desktop GUI + CLI (`src/gui`, `src/cli`)
- Offline HTML report with vendored Plotly.js (`src/reporting`)
- Refined Gmsh→CalculiX→CLI fatigue workflow via `QProcess` (`src/infrastructure/fea_execution_service.cpp`)

The CLI was built and executed successfully; demo output matches the committed
`docs/visualization/DATA_PROVENANCE.md` figures (192.951 MPa corrected hot-spot range,
48.5 rainflow cycles, Miner damage 3.73912e-05).

**Honesty about scope:** The README correctly states the project is a numerical assessment
framework, not a general-purpose FEA solver; synthetic demonstration data is labelled as such;
the full twelve-run refined FEA matrix is incomplete; mesh-convergence evidence is absent.

---

## 2. README inventory

| File path | Main purpose | Audience | Assessment |
|---|---|---|---|
| `README.md` (root) | Project overview, features, workflow, architecture, build, usage, academic stages | Recruiter + engineer | **Good** — accurate, source-verified, well structured. Needs image-path audit and minor navigation tightening. |
| `docs/ARCHITECTURE.md` | Layering, dependency structure, build targets, assessment paths | Engineer | Good. |
| `docs/MATHEMATICAL_MODEL.md` | Formula-to-C++ mapping for every numerical method | Engineer | Excellent, source-linked. |
| `docs/USER_GUIDE.md` | GUI/CLI usage | User | Reviewed. |
| `docs/DEVELOPER_GUIDE.md` | Build and development | Engineer | Reviewed. |
| `docs/VALIDATION_REPORT.md` | Verification scope and limits | Engineer | Reviewed. |
| `docs/KNOWN_LIMITATIONS.md` | Verified/partial/deferred capabilities | Engineer | Reviewed. |
| `docs/REPRODUCIBILITY.md` | Reproducibility statement | Engineer | Reviewed. |
| `docs/RESEARCH_REFERENCES.md` | Bibliography | Engineer | Reviewed. |
| `docs/THESIS_TRACEABILITY.md` | Thesis traceability | Academic | Reviewed. |
| `docs/DECISIONS.md` | Architecture decisions | Engineer | Reviewed. |
| `docs/architecture/README.md` | Numbered diagram catalog 01–20 | Engineer | Good; diagrams need visual redesign (see §3). |
| `docs/architecture/OVERVIEW.md` | Architecture overview | Engineer | Reviewed. |
| `docs/architecture/SUBSYSTEMS.md` | Subsystem map | Engineer | Reviewed. |
| `docs/architecture/OBJECT_MODEL.md` | Object model | Engineer | Reviewed. |
| `docs/architecture/RUNTIME_FLOWS.md` | Runtime flows | Engineer | Reviewed. |
| `docs/architecture/DIAGRAM_CONVENTIONS.md` | Diagram conventions | Engineer | Reviewed. |
| `docs/architecture/DIAGRAM_QA_RESULTS.md` | Diagram QA | Engineer | Reviewed. |
| `docs/architecture/DIAGRAM_QUALITY_AUDIT.md` | Diagram quality audit | Engineer | Reviewed. |
| `docs/architecture/INVENTORY.md` | Diagram inventory | Engineer | Reviewed. |
| `docs/visualization/README.md` | Plot generation | Engineer | Reviewed. |
| `docs/visualization/SCIENTIFIC_PLOTS.md` | Plot catalog | Engineer | Reviewed. |
| `docs/visualization/DATA_PROVENANCE.md` | Data provenance | Engineer | Excellent. |
| `docs/projet/01–06.md` + `guide-demonstration.md` | Six academic stages (French) | Academic | Present; linked correctly from root README. |
| `docs/engineering/*.md` | Engineering audits, performance, defects, requirements | Engineer/QA | Extensive; retained. |
| `docs/ui/*.md` | UI design system, tokens, audits | Designer/engineer | Reviewed for visual identity. |
| `docs/fea/*.md` | FEA integration | Engineer | Reviewed. |
| `docs/demo/*.md` | Demo guides | User | Reviewed. |
| `docs/audit/*.md` | QA/audit reports | QA | Reviewed. |
| `docs/ux-audit/*.md` | UX audit | Designer | Reviewed. |
| `docs/release-qa/*.md` | Release QA | QA | Reviewed. |
| `examples/*/README.md` | Example walkthroughs | User | Reviewed. |
| `datasets/test/README.md` | Dataset docs | Engineer | Reviewed. |

**Finding:** The repository already has extensive, largely accurate documentation. No README
was found to contain incorrect technical claims — all numerical statements trace to source.
The principal gaps are visual (see §3), not textual.

---

## 3. Visual asset audit

### 3.1 Asset inventory and classification

Application screenshots are **preserved unchanged** (per the screenshot preservation rule).

| Asset path | Type | Used by | Quality finding | Action |
|---|---|---|---|---|
| `docs/assets/screenshots/application-overview.png` | Application screenshot | root README | Preserved (byte-for-byte) | KEEP_EXISTING |
| `docs/assets/screenshots/results-light.png` | Application screenshot | root README | Preserved (byte-for-byte) | KEEP_EXISTING |
| `docs/assets/logo/hsa-uq-mark.svg` | Logo/mark | root README | Simple mark, readable | KEEP_EXISTING |
| `docs/assets/architecture/01-system-context.svg` | Architecture diagram (C4 context) | root README, ARCHITECTURE.md | Auto-generated Matplotlib layout; **DejaVu Sans** (non-web-safe, won't render on GitHub); huge 1057×904pt canvas; 13–15px body text becomes ~9px at GitHub width | REPLACE |
| `docs/assets/architecture/02-application-containers.svg` | Architecture diagram (containers) | root README, ARCHITECTURE.md | Same auto-generated/DejaVu Sans issues; 1018×904pt | REPLACE |
| `docs/assets/architecture/03-dependency-layers.svg` | Architecture diagram (layers) | ARCHITECTURE.md | Same issues | REPLACE |
| `docs/assets/architecture/04-domain-subsystems.svg` | Architecture diagram (subsystems) | architecture catalog | Same issues; 57 text elements, dense | REPLACE |
| `docs/assets/architecture/05-stress-processing.svg` | Architecture diagram (stress pipeline) | root README | Same issues | REPLACE |
| `docs/assets/architecture/06-fatigue-engine.svg` | Architecture diagram (fatigue chain) | root README | Same issues | REPLACE |
| `docs/assets/architecture/07-sensitivity-architecture.svg` | Architecture diagram | catalog | Same issues | REPLACE |
| `docs/assets/architecture/08-io-architecture.svg` | Architecture diagram | catalog | Same issues | REPLACE |
| `docs/assets/architecture/09-assessment-components.svg` | Architecture diagram | catalog | Same issues | REPLACE |
| `docs/assets/architecture/10-desktop-architecture.svg` | Architecture diagram | catalog | Same issues; 60 text elements | REPLACE |
| `docs/assets/architecture/11-cli-architecture.svg` | Architecture diagram | catalog | Same issues | REPLACE |
| `docs/assets/architecture/12-fea-integration-architecture.svg` | Architecture diagram (FEA) | root README, ARCHITECTURE.md | Same issues | REPLACE |
| `docs/assets/architecture/13–16-*-class-model.svg` | UML class diagrams | catalog | Same issues; class models very dense (68–81 text elements) | REPLACE (split into focused views) |
| `docs/assets/architecture/17-runtime-sequences.svg` | Sequence diagram | root README | Same issues | REPLACE |
| `docs/assets/architecture/18-reporting-audit.svg` | Architecture diagram | catalog | Same issues | REPLACE |
| `docs/assets/architecture/19-testing-qa.svg` | Architecture diagram | catalog | Same issues | REPLACE |
| `docs/assets/architecture/20-data-lifecycle.svg` | Architecture diagram | root README | Same issues | REPLACE |
| `docs/assets/architecture/*.svg` (older named set) | Duplicate/named diagrams | supplemental | Duplicates of numbered set; auto-generated | REMOVE_REFERENCE (use numbered set) |
| `docs/assets/diagrams/analysis-workflow.svg` | Conceptual workflow | catalog | 980×220 (poor aspect); text not detectable as font (likely converted to paths) | REPLACE |
| `docs/assets/diagrams/software-architecture.svg` | Conceptual architecture | catalog | 980×300 (poor aspect); 5 text elements only, truncated | REPLACE |
| `docs/assets/scientific/01–08, 10-*.svg` | Scientific plots | root README | Well-structured (provenance, log scales, constrained layout) but **DejaVu Sans**; text small at GitHub width | REGENERATE (web-safe font) |
| `docs/assets/scientific/09` | Mesh sensitivity | catalog | **Absent by design** (no verified mesh sequence) — correctly not fabricated | KEEP_ABSENT |

### 3.2 Root causes of poor visuals

1. **Non-web-safe font (`DejaVu Sans`).** Every architecture and scientific SVG declares
   `font-family: 'DejaVu Sans'`. GitHub does not guarantee DejaVu Sans, so the text falls back
   to an unrelated font, breaking measured layout, padding, and readability. This is the single
   largest defect.
2. **Auto-generated Matplotlib diagram layout.** Architecture SVGs use machine-generated
   `patch_`, `text_`, `axes_` groups with absolute coordinates and a fixed ~1018×904pt canvas.
   At GitHub's content-column width (~700px), 13px body text renders at roughly 8–9px effective
   size — below the recommended 12–14px minimum.
3. **Excessive information density.** Class diagrams (13–16) pack 68–81 text elements into one
   view; arrows cross labels; boxes are crowded.
4. **Poor aspect ratios.** `diagrams/analysis-workflow.svg` (980×220) and
   `software-architecture.svg` (980×300) are wide and short, forcing tiny text.
5. **No editable sources.** The committed SVGs are flattened outputs with no DOT/PlantUML/Python
   source checked in, so they cannot be corrected by future maintainers.

### 3.3 Acceptable assets (no action required)

- Scientific plots 01–08 and 10: correct axes, units, log scales, provenance labels, correct
  formulas (verified against `src/domain/*.cpp`). Only the font needs to change.
- Both screenshots: preserved byte-for-byte.
- Logo mark: preserved.

---

## 4. Screenshot preservation list

The following files are application screenshots and must **not** be modified, recolored,
cropped, or replaced:

| Path | Action |
|---|---|
| `docs/assets/screenshots/application-overview.png` | KEEP_EXISTING — DO NOT MODIFY |
| `docs/assets/screenshots/results-light.png` | KEEP_EXISTING — DO NOT MODIFY |

All other (non-screenshot) visuals are replaced or regenerated by this package.

---

## 5. Correctness verification

Every technical statement retained in the rewritten README was cross-checked against source:

| Statement | Source |
|---|---|
| Linear weights 5/3, −2/3 at 0.4t, 1.0t | `src/domain/extrapolation.cpp:61` |
| Quadratic weights 63/25, −56/25, 18/25 at 0.4t, 0.9t, 1.4t | `src/domain/extrapolation.cpp:61–63` |
| thesis_four_point: full=1.0, half=0.5 | `src/domain/rainflow.cpp:133,147` |
| S-N: FAT/m1/m2/NC/Nknee/Ncut, branches, knee, cut-off | `src/domain/sn_curve.cpp` |
| Thickness: `(tref/t)^nt`, only `t > tref` | `src/domain/thickness.cpp:11,27` |
| Miner: `D = Σ n_i/N_i` | `src/domain/damage.cpp`; `docs/MATHEMATICAL_MODEL.md:87` |
| Robustness: deterministic, not physical uncertainty | `src/domain/robustness.cpp:219–221` |
| hsa_core Qt-independent; shared by CLI+desktop | `CMakeLists.txt:40–65, 79–157` |
| Refined FEA via QProcess; synthetic 570-sample history | `src/infrastructure/fea_execution_service.cpp`; `docs/visualization/DATA_PROVENANCE.md` |

No experimental validation, FEA stress contours, or mesh-convergence curves are fabricated.
