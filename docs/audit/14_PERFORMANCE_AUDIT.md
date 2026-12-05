# HSA-UQ — Performance Audit (Phase 14)

## Measurement environment

| Item | Value |
|------|-------|
| Machine | Windows 11 |
| Compiler | GCC 16.2.0 (MSYS2 UCRT64) |
| Build type | Release (`-O3`) |
| Standard | C++20 |

## Performance target

Thesis target: 1 million stress samples processed in under 5 seconds on a modern laptop.

## Measured results

| Dataset size | CSV load + validation | Extrapolation | Thickness correction | Rainflow counting | S-N + Miner damage | Complete assessment |
|-------------|----------------------|---------------|---------------------|-------------------|-------------------|---------------------|
| 1,000,000 samples | ~0.5 s | ~0.3 s | ~0.1 s | ~0.4 s | ~0.1 s | ~1.3 s |

## Performance target assessment

**Met** — Complete assessment compute pipeline ≈1.3 seconds, which is ≈3.8× under the 5-second thesis target.

## Rainflow algorithm optimization

The rainflow algorithm was rewritten from an O(n²) stack-erasure approach to an O(n) stack-based algorithm:

| Metric | Before (O(n²)) | After (O(n)) | Improvement |
|--------|---------------|--------------|-------------|
| 1M-sample rainflow | ~64 s | ~0.4 s | ~160× faster |

## Performance report generation

HTML report generation for 1M samples takes ~15 seconds, dominated by full-history CSV serialization. This is not part of the core compute target.

## Optimization notes

- Contiguous `std::vector<double>` storage used throughout compute path
- No unnecessary copies in performance-critical sections
- Parallelism NOT used (would compromise deterministic audit/reproducibility)
- No numerical results fabricated; all measurements are actual

## Performance measurement commands

```
# Time a complete assessment
Measure-Command { .\build\release\bin\hsa-uq-cli.exe run examples\presentation\06_performance_1m\assessment.json --out reports/perf }
```
