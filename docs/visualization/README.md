# Scientific Visualizations

These figures are generated from versioned inputs and the HSA-UQ assessment
CLI. They use the restrained blue/teal/amber palette from
[`docs/ui/DESIGN_TOKENS.md`](../ui/DESIGN_TOKENS.md). SVG is the committed
format; the Python source and data snapshots remain editable.

## Numbered portfolio suite

The portfolio-facing set is
[`SCIENTIFIC_PLOTS.md`](SCIENTIFIC_PLOTS.md): figures `01`–`08` and `10`, with
the measured performance comparison, method comparison, and explicit evidence
classification. Figure `09` is intentionally absent because the repository does
not contain a verified mesh-refinement sequence; the gap is documented rather
than drawn.

Generate the numbered suite with:

```powershell
python docs/visualization/source/generate_scientific_suite.py `
  --cli build/release/bin/hsa-uq-cli.exe
```

## Regenerate

Build the Release CLI, install the documentation-only plotting dependency,
then run the generator from the repository root:

```powershell
python -m pip install -r docs/visualization/requirements.txt
cmake --preset windows-release
cmake --build build/release --config Release --parallel
python docs/visualization/source/generate_scientific_plots.py `
  --cli build/release/bin/hsa-uq-cli.exe
```

The generator runs the bundled synthetic assessment through the CLI into a
temporary directory, reads its results JSON, and writes the figures under
`docs/assets/scientific/`. `--preview-dir <path>` optionally writes PNG previews
for review; previews are not committed.

## Figure catalog

| Figure | What it shows | Editable source |
|---|---|---|
| [Synthetic reference histories](../assets/scientific/synthetic-reference-histories.svg) | Four sampled stress histories in the bundled synthetic CSV | [`generate_scientific_plots.py`](source/generate_scientific_plots.py) |
| [Extrapolated hot-spot histories](../assets/scientific/extrapolated-hot-spot-histories.svg) | Linear and quadratic outputs, plus their difference | [`generate_scientific_plots.py`](source/generate_scientific_plots.py) |
| [Rainflow and Miner results](../assets/scientific/demo-rainflow-and-damage.svg) | CLI-generated cycle bins and non-zero per-bin damage contributions | [`generate_scientific_plots.py`](source/generate_scientific_plots.py) |
| [Reference-distance sensitivity](../assets/scientific/reference-distance-sensitivity.svg) | Deterministic sampled range/damage pairs and nominal setting | [`generate_scientific_plots.py`](source/generate_scientific_plots.py) |
| [Configured VA S-N curve](../assets/scientific/configured-variable-amplitude-sn-curve.svg) | Primary and secondary branches with configured knee and cut-off stresses | [`generate_scientific_plots.py`](source/generate_scientific_plots.py) |
| [Refined FEA cases](../assets/scientific/refined-fea-case-results.svg) | Two refined geometry variants and their generated-history assessments | [`refined_fea_assessment.json`](source/refined_fea_assessment.json) |

Every SVG contains an accessible title and description. Each figure labels its
source and identifies synthetic or solver-derived evidence in the graphic
itself. See [Data Provenance](DATA_PROVENANCE.md) for the exact inputs,
assumptions and limitations.

The configured VA S-N plot uses the primary slope above the derived knee
stress, the secondary slope between the knee and cut-off, and no damage
contribution below the cut-off. The equations and configured parameters are
recorded in [Data Provenance](DATA_PROVENANCE.md).
