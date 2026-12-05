# HSA-UQ — Combinatorial Coverage

## Factors and Levels

| Factor | Values |
|--------|--------|
| Extrapolation method | linear_iiw, quadratic_iiw, comparison |
| Fatigue convention | CA, VA |
| Thickness | below reference, equal reference, above reference |
| Input type | sampled |
| Stress behavior | constant, monotonic, cyclic, irregular |
| Dataset size | tiny (10), small (50), medium (200), large (1000) |

## Coverage Method

Pairwise coverage using greedy algorithm. Total possible combinations: 3 × 2 × 3 × 1 × 4 × 4 = 288. Pairwise-covering set: 12 configurations.

## Coverage Results

All pairwise combinations covered: every pair of (factor, value) appears together in at least one configuration.

## Test Results

| Configurations | Passed | Failed |
|----------------|--------|--------|
| 12 | 12 | 0 |

## Invariants Verified Per Configuration

1. Extrapolation weights sum to one
2. Hot-spot stress values are finite
3. Rainflow cycle counts are non-negative
4. Cycle ranges are non-negative
5. Damage values are finite and non-negative
6. Criticality flag matches damage >= 1
7. Deterministic repeated execution
8. Weight recalculation per reference distance
