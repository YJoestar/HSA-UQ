# Random Generation Report

## Master seed
- Master seed: `0x485341554151` ("HSAUAQ")
- Derived per-campaign seeds: `masterSeed ^ campaignSalt`
- Per-case seeds: `campaignSeed ^ (i * constant)` (64-bit constants per campaign)

## Generator
- C++ `std::mt19937` / `std::mt19937_64` (deterministic within same platform/toolchain build)
- Uniform real/int helpers; mode selection for history shapes.

## Input distributions (summary)
- Extrapolation: ratios uniform in [0.05,3.5] with spacing constraints; coefficients uniform in bounded ranges; includes nominal IIW points and invalid cases.
- Rainflow: sample counts 0-200; modes constant/monotonic/alternating/random-walk/sinusoidal/plateaus; amplitudes up to 500 MPa; noise added.
- SN: FAT 20-300 MPa, m1 2-6, m2>m1, nc 1e5-5e6, nk/ncut scaled; both CA/VA.
- Miner: ranges 1-500 MPa, cycles 0-10000, 1-10 bins.
- Pipeline e2e: 5-200 samples, dt 0.001-1.0s, sinusoidal+noise base field, linear/quadratic field components, plate thickness 10-60mm, n_t 0-0.3.
- Assessment e2e: 5-120 samples, comparison/linear/quadratic, VA/CA, robustness enabled every 5th case.
- CSV mutations: structural mutations, NaN/Inf/overflow, duplicate/non-monotonic timestamps, BOM/semicolon, random printable strings.
- JSON mutations: missing/invalid fields, wrong schema, bad convention, invalid numeric domains, malformed JSON strings.

## Reproducibility
- Failures record case id and seed in `qa/results/failures.json`.
- Full campaign summary in `qa/results/campaign_summary.csv` and `qa/results/summary.json`.
- Rerun command: `build\Release\bin\hsa-qa-runner.exe --full` (from repo root; set TMP/TEMP to writable path on low-disk systems).

## Limitations
- Not platform-independent bitwise reproducible across different standard-library implementations.
- Randomized campaigns are not independent proofs of correctness; they are evidence over sampled input space.
- No coverage-guided fuzzing (libFuzzer/AFL) was run.
