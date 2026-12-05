# Combinatorial Coverage

## Executed (service-level e2e campaign)
The 10,000 assessment e2e scenarios covered combinations across:
- Method: `comparison` (1/3), `linear_iiw` (1/3), `quadratic_iiw` (1/3)
- Fatigue convention: `VA` / `CA` (random)
- Thickness: random 10–60 mm (below/around/above t_ref=25mm)
- n_t: random 0.0–0.35
- Robustness enabled: every 5th case (enabled/disabled)
- History size: 5–120 samples
- Signal shape: sinusoidal + noise + occasional plateaus

## Not executed as explicit pairwise matrix
A full pairwise/three-way covering array across all requested GUI/config factors (language, theme, project state, execution state, output destination, invalid transitions) was **not generated as a separate artifact**. This is a gap.

## High-risk combinations exercised
- Comparison + robustness enabled + random thickness above/below tref
- CA convention + low ranges (below knee/cutoff behavior indirectly exercised)
- VA convention + variable thickness correction
- Linear/quadratic on same generated quadratic/linear-compatible fields (metamorphic campaign)

## Gaps
- GUI state combinations (language/theme/dialog/page/run/cancel) not systematically covered.
- File-system destination permission matrix not covered.
- FEA solver availability matrix not covered.
- Large dataset sizes (>200 samples in e2e; some numerical up to 200) only lightly covered.
