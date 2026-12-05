# Curve Validation Report

## Status
PARTIAL.

## Executed checks
- Demo offline HTML report generated via `ReportGenerator::generate()`.
- Structural checks on generated HTML:
  - contains `Plotly.newPlot` (chart script present)
  - contains no external `<script src="http...">`
  - contains project/content markers
- Numerical source data for report came from real assessment pipeline output (not a plotting stub).

## Not executed (required for full confidence)
- Point-by-point comparison of rendered chart series to underlying numerical vectors for all chart types.
- S-N chart reference-point mathematical audit (FAT/knee/cutoff plotted coordinates).
- Rainflow histogram bin/value audit against computed histogram.
- Mesh/sensitivity chart audit with real data.
- GUI screenshot-based visual regression at 100/125/150% DPI.
- Dark/light theme chart legibility audit.
- Exported chart/data consistency audit.

## Conclusion
Report plotting path smoke-passed; full scientific-curve validation is incomplete.
