# Design Research — HSA-UQ Documentation Redesign

**Purpose:** Record which professional practices were adopted from reference projects and
why, per the assignment requirement to study successful scientific and software-engineering
projects before redesigning. Sources were studied for principles only; nothing was copied.

---

## 1. Software README references

### Open3D (isl-org/Open3D)

Practices adopted:
- **Hero section with name + one-line description + technology badges** — gives a recruiter
  an immediate 30-second understanding.
- **Clear documentation hierarchy** (installation → tutorials → API reference) — mirrored in
  the root README's "Documentation" navigation table.
- **Feature table with status** — the "Implemented capabilities" table shows each capability
  with implementation status and evidence, avoiding unsupported marketing claims.
- **Honest limitations** — the README separates what is implemented, partial, and deferred.

### Ceres Solver (ceres-solver/ceres-solver)

Practices adopted:
- **Technical credibility over marketing** — no "revolutionary" language; precise capability
  statements.
- **Installation and build instructions front and center** — copy-ready CMake commands for the
  tested local toolchain (MSYS2 UCRT64, GCC 16.2, CMake 4.5.1, Qt 6.12.1).
- **API references and examples** — links to `USER_GUIDE.md`, `DEVELOPER_GUIDE.md`, and the
  CLI quick-start with real commands.
- **Testing and reproducibility** — dedicated sections for verification (AV1–AV10) and
  reproducibility.

---

## 2. Scientific-engineering references

### pyLife (boschresearch/pylife)

Practices adopted:
- **Organize by engineering concept:** stress processing → rainflow counting → S-N curves →
  damage → mesh operations. The README's "Engineering workflow" and "Scientific methodology"
  sections follow this progression.
- **Explicit convention naming:** the rainflow convention is named `thesis_four_point` and
  serialized, not hidden behind a generic label (matches pyLife's convention transparency).
- **Distinguish CA and VA S-N branches** — documented in `MATHEMATICAL_MODEL.md` and shown in
  the S-N figure.

### py-fatigue (owi-lab/py_fatigue)

Practices adopted:
- **Cycle-counting explanations with reversal points** — reflected in the fatigue chain
  diagram and the `03-rainflow-bins` figure.
- **Miner damage as `D = Σ n_i/N_i` with clear threshold semantics** — `D ≥ 1` labelled a
  design criticality index, not a physical failure threshold.
- **Reproducible engineering workflows** — the CLI produces JSON/CSV/audit artifacts with
  SHA-256 provenance.

---

## 3. Architecture diagram standards

### C4 Model (c4model.com)

Practices adopted:
- **Explicit scope per diagram** — system context, containers, components, and runtime
  sequences are separate diagrams; system-level and class-level concerns are never mixed.
- **Explicit relationships with labelled arrows** — every arrow has a meaningful direction
  and label (e.g., "QProcess, async", "links hsa_core", "serialized results").
- **Consistent naming and a legend** — node kinds use a shared palette (app/domain/external/
  file) and every diagram carries a title, scope line, and legend.
- **Progressive disclosure** — the root README shows context + containers; deeper views live
  in `docs/architecture/README.md`.

**Not adopted (and correctly avoided):** mixing class-level UML into a system context diagram;
using composition diamonds for mere pointer associations (ownership verified from C++ before
any aggregation/composition is drawn).

---

## 4. Scientific graph quality

### Matplotlib constrained layout & accessibility (WCAG 2.2)

Practices adopted:
- **Constrained layout** so nothing is clipped; every axis has a descriptive title, units,
  and legible ticks.
- **Logarithmic scales only where mathematically appropriate** (S-N curve, rainflow ranges,
  performance throughput) and explicitly flagged "(log scale)".
- **Color never used alone to identify curves** — color + line style + markers + legend.
- **Restrained, colorblind-conscious palette** drawn from the HSA-UQ design tokens
  (`#245A7A` blue, `#0F766E` teal, `#9A6700` amber, `#5B6875` slate, `#111827` ink).
- **Provenance on every figure** — source data, synthetic/real classification, and
  reproduction notes printed on each plot.
- **Selectable text in SVG** (`svg.fonttype = "none"`).

---

## 5. Visual identity (extracted, not invented)

Extracted from `resources/branding/BRAND_GUIDELINES.md` and `docs/ui/DESIGN_TOKENS.md`:

| Role | Value | Source |
|---|---|---|
| Primary / navy | `#245A7A` | design tokens `info` / chart series 1 |
| Teal | `#0F766E` | design tokens `accentTeal` / chart series 2 |
| Amber / hot-spot | `#9A6700` | theme (darker amber for legible text) |
| Slate | `#5B6875` | design tokens / chart muted |
| Ink (text) | `#111827` | design tokens `textPrimary` |
| Paper / background | `#F5F7F9` | theme |
| Font stack | `Segoe UI, Noto Sans, Arial, sans-serif` | design tokens typography |

**Not adopted:** glassmorphism, neon gradients, 3D effects, stock photos, decorative icons,
excessive badges, or AI-generated imagery with embedded text. The documentation uses restrained
color and strong typography, matching the real desktop application's light theme.

---

## 6. Font decision

All generated SVGs and plots use a **web-safe sans-serif stack**
`Segoe UI, Noto Sans, Arial, Liberation Sans, DejaVu Sans`. This replaces the previous
`DejaVu Sans`-only declaration, which is not guaranteed on GitHub and caused fallback-layout
breakage. Text remains real, selectable `<text>` in SVGs with measured sizes (minimum ~12–14px
effective at GitHub display width).
