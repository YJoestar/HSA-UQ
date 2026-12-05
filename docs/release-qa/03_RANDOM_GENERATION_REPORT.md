# HSA-UQ — Random Generation Report

## Master Seed

0x48534155 ("HSAUAQ")

## Random Generation Approach

All random generation uses std::mt19937_64 with per-case seeds derived from the master seed using XOR with golden ratio multiples. Each test case records its seed for reproducibility.

## Campaign Results

| Campaign | Cases | Assertions | Failures | Seed |
|----------|-------|------------|----------|------|
| extrapolation_properties | 25,000 | 425,035 | 0 | 0x48534155^0x11 |
| rainflow_properties | 25,000 | 2,430,217 | 0 | 0x48534155^0x22 |
| sn_thickness_properties | 15,000 | 372,794 | 0 | 0x48534155^0x33 |
| miner_properties | 15,000 | 105,000 | 0 | 0x48534155^0x44 |
| pipeline_metamorphic_e2e | 20,000 | 13,266,712 | 0 | 0x48534155^0x55 |
| assessment_e2e | 10,000 | 138,670 | 0 | 0x48534155^0x66 |
| csv_mutation | 60,000 | 74,621 | 0 | 0x48534155^0x77 |
| json_mutation | 40,000 | 39,547 | 0 | 0x48534155^0x88 |
| fault_injection | 18 | 26 | 0 | 0x48534155^0x99 |
| report_cli_smoke | 4 | 18 | 0 | Fixed |

**Total: 210,022 cases, 16,852,640 assertions, 0 failures**

## Metamorphic Properties Verified

1. **Constant translation**: Adding constant offset to all stress inputs translates extrapolated hot-spot stress by same amount; cycle histogram invariant
2. **Positive scaling**: Scaling all stress inputs by positive factor scales extrapolated stress, cycle ranges, and cycle means by same factor
3. **Determinism**: Same input produces identical output on repeated execution

## Invariant Properties Verified

1. Extrapolation weights sum to one (within 1e-12)
2. Rainflow cycle bins sum to total cycle count
3. Full cycle weight = 1.0, half cycle weight = 0.5
4. S-N continuity at knee (relative difference <= 1e-4)
5. S-N monotonicity (higher range = shorter/equal life)
6. Thickness identity at t = tref (factor = 1.0)
7. Miner damage one-bin identity (D = n/N)
8. Miner damage additivity (split/recombine preserves total)
9. Miner damage below cutoff = 0
10. Non-negative cycle ranges and counts
