# Merge Instructions — HSA-UQ README & Visual Redesign

**Purpose:** Tell the integrating AI agent exactly where every deliverable file belongs in the
HSA-UQ repository and what action to take. Do not guess paths — use this table.

**Repository:** https://github.com/YJoestar/HSA-UQ  
**Target branch:** `main`  
**Package root:** `HSA-UQ-README-REDESIGN/` (this directory)

## Action definitions

| Action | Meaning |
|---|---|
| `REPLACE` | Overwrite the existing repository file at the repository path with this package's file. |
| `ADD` | Add a new file at the repository path (must not already exist, or overwrite intentionally). |
| `KEEP_EXISTING` | Leave the repository file untouched. Do not overwrite. |
| `REMOVE_REFERENCE` | Remove the referenced image path from the README that points to it (the asset is superseded/removed). |
| `MANUAL_REVIEW` | A human must decide; the package provides context but no automatic action. |

---

## File mapping table

| Deliverable path (in this package) | Intended repository path | Action | Notes |
|---|---|---|---|
| `README_REDESIGN/README.md` | `README.md` | REPLACE | Replaces the root README. All image paths point to `docs/assets/...`. |
| `README_REDESIGN/nested-readmes/` | *(none — see below)* | — | No nested README files are added; existing nested docs are retained. |
| `docs/assets/architecture/system-context.svg` | `docs/assets/architecture/system-context.svg` | REPLACE | New web-safe-font C4 context diagram. |
| `docs/assets/architecture/application-containers.svg` | `docs/assets/architecture/application-containers.svg` | REPLACE | New web-safe-font container diagram. |
| `docs/assets/architecture/dependency-layers.svg` | `docs/assets/architecture/dependency-layers.svg` | REPLACE | New web-safe-font dependency layers. |
| `docs/assets/architecture/stress-processing.svg` | `docs/assets/architecture/05-stress-processing.svg` | REPLACE | Root README references `05-stress-processing.svg`. |
| `docs/assets/architecture/fatigue-engine.svg` | `docs/assets/architecture/06-fatigue-engine.svg` | REPLACE | Root README references `06-fatigue-engine.svg`. |
| `docs/assets/architecture/fea-integration.svg` | `docs/assets/architecture/12-fea-integration-architecture.svg` | REPLACE | Root README references `12-fea-integration-architecture.svg`. |
| `docs/assets/architecture/runtime-sequences.svg` | `docs/assets/architecture/17-runtime-sequences.svg` | REPLACE | Root README references `17-runtime-sequences.svg`. |
| `docs/assets/architecture/data-lifecycle.svg` | `docs/assets/architecture/20-data-lifecycle.svg` | REPLACE | Root README references `20-data-lifecycle.svg`. |
| `docs/assets/scientific/01-hotspot-reference-distances.svg` | `docs/assets/scientific/01-hotspot-reference-distances.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/scientific/02-extrapolated-histories.svg` | `docs/assets/scientific/02-extrapolated-histories.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/scientific/03-rainflow-bins.svg` | `docs/assets/scientific/03-rainflow-bins.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/scientific/04-miner-contributions.svg` | `docs/assets/scientific/04-miner-contributions.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/scientific/05-reference-distance-sensitivity.svg` | `docs/assets/scientific/05-reference-distance-sensitivity.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/scientific/06-configured-sn-curve.svg` | `docs/assets/scientific/06-configured-sn-curve.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/scientific/07-refined-fea-cases.svg` | `docs/assets/scientific/07-refined-fea-cases.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/scientific/08-method-comparison.svg` | `docs/assets/scientific/08-method-comparison.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/scientific/10-performance-comparison.svg` | `docs/assets/scientific/10-performance-comparison.svg` | REPLACE | Web-safe-font regeneration. |
| `docs/assets/illustrations/welded-joint-concept.svg` | `docs/assets/illustrations/welded-joint-concept.svg` | ADD | New IIW type-a reference-distance schematic. |
| `docs/assets/illustrations/hotspot-extrapolation-concept.svg` | `docs/assets/illustrations/hotspot-extrapolation-concept.svg` | ADD | New linear/quadratic extrapolation concept (illustrative, labelled). |
| `docs/assets/illustrations/project-hero.svg` | `docs/assets/illustrations/project-hero.svg` | ADD | New project hero illustration. |
| `docs/visual-sources/architecture/generate_architecture.py` | `docs/visual-sources/architecture/generate_architecture.py` | ADD | Editable source for architecture diagrams. |
| `docs/visual-sources/scientific/generate_scientific_plots.py` | `docs/visual-sources/scientific/generate_scientific_plots.py` | ADD | Editable source for scientific plots. |
| `audit/README_AND_ASSET_AUDIT.md` | `docs/audit/README_AND_ASSET_AUDIT.md` | ADD | Full audit report. |
| `audit/DESIGN_RESEARCH.md` | `docs/audit/DESIGN_RESEARCH.md` | ADD | Design research summary. |
| `audit/DATA_PROVENANCE.md` | `docs/audit/DATA_PROVENANCE.md` | ADD | Visual data provenance. |
| `audit/MERGE_INSTRUCTIONS.md` | `docs/audit/MERGE_INSTRUCTIONS.md` | ADD | This file. |
| `audit/PACKAGE_MANIFEST.md` | `docs/audit/PACKAGE_MANIFEST.md` | ADD | Complete file manifest. |

## Path-correction notes for the root README

The replacement `README.md` references these architecture assets by their **numbered** names
(which already exist in the repository):

- `docs/assets/architecture/01-system-context.svg`
- `docs/assets/architecture/02-application-containers.svg`
- `docs/assets/architecture/03-dependency-layers.svg`
- `docs/assets/architecture/05-stress-processing.svg`
- `docs/assets/architecture/06-fatigue-engine.svg`
- `docs/assets/architecture/12-fea-integration-architecture.svg`
- `docs/assets/architecture/17-runtime-sequences.svg`
- `docs/assets/architecture/20-data-lifecycle.svg`

The package REPLACES the matching numbered files. Where the package filename differs from the
repository filename (e.g. `system-context.svg` → `01-system-context.svg`), copy the package file
onto the repository's numbered path as shown in the table above.

## Screenshot preservation (do NOT touch)

| Repository path | Action |
|---|---|
| `docs/assets/screenshots/application-overview.png` | KEEP_EXISTING — DO NOT MODIFY |
| `docs/assets/screenshots/results-light.png` | KEEP_EXISTING — DO NOT MODIFY |
| `docs/assets/logo/hsa-uq-mark.svg` | KEEP_EXISTING — DO NOT MODIFY |

The integration agent must not overwrite these files.

## Assets removed / references retired

The following older auto-generated diagram files are superseded by the numbered set and are no
longer referenced by the replacement README. They may be left in place (harmless) or removed at
the integrator's discretion:

- `docs/assets/architecture/application-containers.svg` (duplicate of `02-application-containers.svg`)
- `docs/assets/architecture/assessment-components.svg` (duplicate of `09-assessment-components.svg`)
- `docs/assets/architecture/assessment-object-model.svg` (duplicate of `15-assessment-class-model.svg`)
- `docs/assets/architecture/cli-assessment-sequence.svg`
- `docs/assets/architecture/data-lineage.svg` (duplicate of `20-data-lifecycle.svg`)
- `docs/assets/architecture/dependency-layers.svg` (duplicate of `03-dependency-layers.svg`)
- `docs/assets/architecture/domain-subsystems.svg` (duplicate of `04-domain-subsystems.svg`)
- `docs/assets/architecture/fatigue-domain-class-model.svg` (duplicate of `13-domain-class-model.svg`)
- `docs/assets/architecture/fea-process-sequence.svg`
- `docs/assets/architecture/fea-process-state.svg`
- `docs/assets/architecture/fea-ui-class-model.svg`
- `docs/assets/architecture/gui-assessment-sequence.svg`
- `docs/assets/architecture/input-validation-sequence.svg`
- `docs/assets/architecture/quality-test-map.svg` (duplicate of `19-testing-qa.svg`)
- `docs/assets/architecture/reporting-audit-flow.svg` (duplicate of `18-reporting-audit.svg`)
- `docs/assets/architecture/result-error-contract.svg`
- `docs/assets/architecture/system-context.svg` (duplicate of `01-system-context.svg`)
- `docs/assets/diagrams/analysis-workflow.svg`
- `docs/assets/diagrams/software-architecture.svg`

Action for these: `MANUAL_REVIEW` — delete if desired, or leave; the replacement README does not
reference them.

## Verification checklist for the integrator

- [ ] `git status` shows only intended files changed/added; no screenshot modified.
- [ ] `git diff --stat` confirms `docs/assets/screenshots/*` and `docs/assets/logo/*` are unmodified.
- [ ] All `![...](docs/assets/...)` image paths in the replacement `README.md` resolve to files that exist.
- [ ] Build instructions in the README match the local toolchain (CMake, Qt 6, GCC 16.2).
- [ ] Regeneration scripts run: `python docs/visual-sources/architecture/generate_architecture.py ...` and the scientific plot script with `--cli`.
