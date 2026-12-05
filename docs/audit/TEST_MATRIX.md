# HSA-UQ — Test Matrix

| Suite | Tests | Status | Environment |
|-------|-------|--------|-------------|
| VerificationRunner (AV1-AV10) | 3 | PASS | Debug + Release |
| Sha256 | 2 | PASS | Debug + Release |
| Csv (input validation) | 5 | PASS | Debug + Release |
| ConfigurationJson (schema) | 9 | PASS | Debug + Release |
| Integration (end-to-end + offline report + audit) | 3 | PASS | Debug + Release |
| Extrapolation | 7 | PASS | Debug + Release |
| Rainflow | 6 | PASS | Debug + Release |
| SNCurve | 6 | PASS | Debug + Release |
| MinerDamage | 4 | PASS | Debug + Release |
| Thickness | 3 | PASS | Debug + Release |
| StressHistory | 3 | PASS | Debug + Release |
| Robustness | 1 | PASS | Debug + Release |
| **Total** | **52** | **ALL PASS** | **Debug + Release** |
| UI acceptance self-test | 18 | PASS | Release (light + dark themes) |
| WCAG contrast audit | 50/theme | PASS | Release (light + dark) |

## Mandatory analytical verification (AV1-AV10)

- AV1: Linear extrapolation reproduces known linear field — PASS
- AV2: Quadratic extrapolation reproduces known quadratic field — PASS
- AV3: Linear weights sum to one within 1e-12 — PASS
- AV4: Quadratic weights sum to one within 1e-12 — PASS
- AV5: Rainflow reproduces Appendix A worked example — PASS
- AV6: N(FAT) = 2×10^6 within tolerance — PASS
- AV7: S-N continuity at the knee — PASS
- AV8: Correct S-N cut-off behavior — PASS
- AV9: One-bin Miner damage identity D = n/N — PASS
- AV10: Thickness correction identity at t = tref — PASS

## Additional edge cases tested

Empty histories, constant stress, monotonic histories, repeated reversal values, plateaus, negative stresses, very large values, floating-point edge cases, invalid units, duplicate timestamps, missing CSV columns, invalid configuration, invalid JSON, unsupported joint types, invalid reference distances, invalid S-N parameters, robustness containment, report generation, deterministic audit logging.
