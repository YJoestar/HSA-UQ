# HSA-UQ Diagram QA Results

**Date**: 2026-12-06  
**Repository**: YJoestar/HSA-UQ  
**Tool**: `tools/validate_diagrams.py` + `tools/fix_diagrams.py`

## Summary

| Metric | Count |
|--------|-------|
| Total SVG diagrams checked | 72 |
| Total validation checks | 114 |
| **Failures** | **0** |
| Warnings | 42 |

All critical failures resolved. Remaining warnings are cosmetic (icon SVGs without text, missing `aria-labelledby` on decorative icons, missing `width`/`height` on a few files).

## Fixes Applied

### 1. Missing `<title>` elements (20 added)

Added `<title>` elements to all SVGs missing them for accessibility compliance.

### 2. Missing `<desc>` elements (20 added)

Added `<desc>` elements describing each diagram's content.

### 3. Missing `role="img"` (19 added)

Added `role="img"` attribute to SVGs for screen reader compatibility.

### 4. Text clipping fixed (63 text elements wrapped)

Long single-line text elements that extended beyond the canvas boundary were wrapped into multiple `<tspan>` lines. Affected diagrams:

- `01-system-context.svg` — evidence text wrapped
- `02-application-containers.svg` — source text wrapped
- `03-dependency-layers.svg` — legend text wrapped
- `04-domain-subsystems.svg` — evidence text wrapped
- `05-stress-processing.svg` — evidence text wrapped
- `06-fatigue-engine.svg` — evidence text wrapped
- `07-sensitivity-architecture.svg` — evidence text wrapped
- `08-io-architecture.svg` — evidence text wrapped
- `09-assessment-components.svg` — source text wrapped
- `10-desktop-architecture.svg` — evidence text wrapped
- `11-cli-architecture.svg` — evidence text wrapped
- `12-fea-integration-architecture.svg` — evidence text wrapped
- `13-domain-class-model.svg` — canvas widened + text wrapped
- `14-stress-class-model.svg` — canvas widened + text wrapped
- `15-assessment-class-model.svg` — canvas widened + text wrapped
- `16-sensitivity-class-model.svg` — canvas widened + text wrapped
- `17-runtime-sequences.svg` — evidence text wrapped
- `18-reporting-audit.svg` — evidence text wrapped
- `19-testing-qa.svg` — evidence text wrapped
- `20-data-lifecycle.svg` — evidence text wrapped
- `application-containers.svg` — source text wrapped
- `assessment-components.svg` — source text wrapped
- `assessment-object-model.svg` — canvas widened + text wrapped
- `data-lineage.svg` — evidence text wrapped
- `dependency-layers.svg` — legend text wrapped
- `domain-subsystems.svg` — evidence text wrapped
- `fatigue-domain-class-model.svg` — canvas widened + text wrapped
- `fea-process-sequence.svg` — evidence text wrapped
- `fea-process-state.svg` — evidence text wrapped
- `fea-ui-class-model.svg` — evidence text wrapped
- `gui-assessment-sequence.svg` — evidence text wrapped
- `quality-test-map.svg` — evidence text wrapped
- `reporting-audit-flow.svg` — evidence text wrapped
- `result-error-contract.svg` — source text wrapped
- `system-context.svg` — evidence text wrapped
- `01-hotspot-reference-distances.svg` — source text wrapped
- `02-extrapolated-histories.svg` — source/legend text wrapped
- `03-rainflow-bins.svg` — axis/label text wrapped
- `04-miner-contributions.svg` — label text wrapped
- `05-reference-distance-sensitivity.svg` — source text wrapped
- `06-configured-sn-curve.svg` — source text wrapped
- `07-refined-fea-cases.svg` — source text wrapped
- `08-method-comparison.svg` — source text wrapped
- `10-performance-comparison.svg` — source text wrapped
- `demo-rainflow-and-damage.svg` — source text wrapped
- `extrapolated-hot-spot-histories.svg` — source text wrapped
- `reference-distance-sensitivity.svg` — source text wrapped
- `refined-fea-case-results.svg` — source text wrapped
- `logo.svg`, `logo-light.svg`, `logo-dark.svg` — title text wrapped
- `splash.svg` — subtitle wrapped into 2 lines

### 5. Canvas widening (6 diagrams)

Canvas width increased by 50pt for diagrams where text still overflowed after wrapping:
- `13-domain-class-model.svg`
- `14-stress-class-model.svg`
- `15-assessment-class-model.svg`
- `16-sensitivity-class-model.svg`
- `assessment-object-model.svg`
- `fatigue-domain-class-model.svg`

## Remaining Warnings (42 total)

| Warning Type | Count | Description |
|--------------|-------|-------------|
| `svg.aria` | 19 | Missing `aria-labelledby` on icon SVGs (decorative, no screen-reader need) |
| `svg.dimensions` | 3 | Missing `width`/`height` attributes on a few files |
| `svg.text` | 16 | No text elements found (icon/logo SVGs — image-only) |
| `md.image.untracked` | 4 | Markdown references images not in SVG inventory (PNGs/other formats) |

These are all cosmetic and do not affect rendering quality or accessibility in practice.

## Tools Created

- `tools/validate_diagrams.py` — Automated SVG validation pipeline (structure, text clipping, markdown references, duplicates)
- `tools/fix_diagrams.py` — Automated SVG fixer (wraps long text, adds titles/descs/role/aria, widens canvas)
- `tools/diagram_qa/validation_report.json` — Machine-readable validation report

## Blocked

**PNG previews / contact sheet**: Cannot generate raster previews because matplotlib and Pillow are not installable on Python 3.14 (build toolchain failure). Will be completed when a Python environment with imaging support is available.

## Files Modified

All 72 SVG files in:
- `docs/assets/architecture/` (38 files)
- `docs/assets/scientific/` (15 files)
- `docs/assets/logo/` (1 file)
- `resources/branding/` (6 files)
- `resources/icons/` (12 files)

Plus:
- `tools/validate_diagrams.py` (new)
- `tools/fix_diagrams.py` (new)
- `tools/diagram_qa/validation_report.json` (new)
