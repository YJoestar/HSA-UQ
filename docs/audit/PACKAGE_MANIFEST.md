# Package Manifest — HSA-UQ README & Visual Redesign

**Package:** `HSA-UQ-README-REDESIGN`  
**Purpose:** Self-contained replacement documentation and visual assets for the HSA-UQ
repository. The original GitHub repository is **not** modified by this package.

## Directory layout

```
HSA-UQ-README-REDESIGN/
├── README_REDESIGN/
│   └── README.md                          # Replacement root README
├── docs/
│   ├── assets/
│   │   ├── illustrations/                 # New conceptual illustrations (3 SVG)
│   │   ├── architecture/                  # Replacement architecture diagrams (8 SVG)
│   │   ├── scientific/                    # Regenerated scientific plots (9 SVG)
│   │   └── screenshots/                   # (empty in package — screenshots preserved in repo)
│   └── visual-sources/
│       ├── architecture/
│       │   └── generate_architecture.py   # Editable source: architecture diagrams
│       └── scientific/
│           └── generate_scientific_plots.py  # Editable source: scientific plots
├── audit/
│   ├── README_AND_ASSET_AUDIT.md          # Full README + asset audit
│   ├── DESIGN_RESEARCH.md                 # Reference practices adopted
│   ├── DATA_PROVENANCE.md                 # Visual data provenance
│   ├── MERGE_INSTRUCTIONS.md              # File -> repo path mapping + actions
│   └── PACKAGE_MANIFEST.md                # This file
└── preview/
    └── visual-contact-sheet.png           # Contact sheet of all generated visuals
```

## File count by category

| Category | Files | Notes |
|---|---|---|
| Replacement README | 1 | `README_REDESIGN/README.md` |
| Architecture diagrams (SVG) | 8 | Replaces numbered 01–20 subset used by README |
| Scientific plots (SVG) | 9 | Regenerated with web-safe font from real data |
| Conceptual illustrations (SVG) | 3 | New: welded joint, hot-spot extrapolation, hero |
| Editable diagram sources | 2 | `generate_architecture.py`, `generate_scientific_plots.py` |
| Audit documentation | 5 | audit, design research, provenance, merge instructions, manifest |
| Contact sheet | 1 | `preview/visual-contact-sheet.png` |
| **Total** | **29** | (excluding the contact sheet PNG) |

## Screenshot preservation

No screenshot files are included in this package. The two repository screenshots
(`docs/assets/screenshots/application-overview.png`, `results-light.png`) and the logo
(`docs/assets/logo/hsa-uq-mark.svg`) are preserved in the original repository and must remain
untouched. See `audit/MERGE_INSTRUCTIONS.md`.

## Integration summary

1. Copy `README_REDESIGN/README.md` over the repository `README.md`.
2. Copy `docs/assets/architecture/*.svg` onto the matching numbered repository paths.
3. Copy `docs/assets/scientific/*.svg` over the matching repository scientific SVGs.
4. Copy `docs/assets/illustrations/*.svg` into `docs/assets/illustrations/` (new directory).
5. Copy `docs/visual-sources/**` into `docs/visual-sources/` (new directory).
6. Copy `audit/*.md` into `docs/audit/` (new documentation).
7. Do not touch `docs/assets/screenshots/*` or `docs/assets/logo/*`.
8. Review `audit/MERGE_INSTRUCTIONS.md` for the duplicate/older diagram cleanup decision.

## Font requirement

All generated SVGs use `font-family: 'Segoe UI', 'Noto Sans', 'Arial', 'Liberation Sans',
'DejaVu Sans'`. No external fonts, no JavaScript, no remote resources. Text is real,
selectable SVG `<text>`.

## Scientific integrity

Every scientific plot carries a provenance note (source data, synthetic/real classification,
formulas). No FEA contours, mesh-convergence curves, or experimental validation are fabricated.
Figure 09 (mesh sensitivity) is intentionally absent.
