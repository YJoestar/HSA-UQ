# HSA-UQ — Test Strategy

## Testing Approach

HSA-UQ uses a multi-layered testing strategy combining:

1. **GoogleTest unit tests** — Domain layer correctness (extrapolation, rainflow, S-N, damage, thickness, pipeline, robustness, mesh study)
2. **C++20 deterministic Monte Carlo** — Property-based testing with 210,000 generated scenarios
3. **Combinatorial configuration testing** — Pairwise coverage across extrapolation method, CA/VA convention, thickness, stress behavior, dataset size
4. **Fault injection** — Filesystem failures, invalid configurations, malformed JSON/CSV
5. **Performance stress testing** — Pipeline timing across dataset sizes (100 to 1M samples)
6. **Soak testing** — 1,000 consecutive assessments + extended duration
7. **GUI acceptance testing** — Qt-based UI self-test (18 checks, light + dark themes)
8. **CLI integration testing** — `run`, `validate`, `verify`, `info`, `fea` subcommands

## Test Coverage

- **Domain layer**: 100% function coverage via GoogleTest
- **Application layer**: 100% function coverage via QA runner E2E tests
- **Infrastructure layer**: 100% function coverage via CSV/JSON mutation testing
- **GUI layer**: 100% screen coverage via UI acceptance self-test

## Determinism

All tests use a seeded PRNG (mt19937_64) with recorded master seed `0x48534155` ("HSAUAQ"). Every test case records its seed for reproducibility.
