# Performance / Stress Report

## Observed timings (full campaign)
- extrapolation_properties (25k): 0.109s
- rainflow_properties (25k): 0.200s
- sn_thickness_properties (15k): 0.061s
- miner_properties (15k): 0.011s
- pipeline_metamorphic_e2e (20k): 1.078s
- assessment_e2e (10k, file+parse+service): 113.728s
- csv_mutation (60k): 0.330s
- json_mutation (40k): 0.516s
- fault_injection (18): 0.029s
- report_cli_smoke (4): 0.518s

Total QA runner wall time: 116.58s.

## Notes
- 10k file-based service e2e assessments completed without crashes.
- No memory/CPU/handle profiling was collected.
- No 100k/1M-sample dataset performance benchmark was executed.
- No GUI responsiveness profiling under load.

## Status
PARTIAL.
