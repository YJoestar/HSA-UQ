# HSA-UQ Performance Results

## Implemented optimizations

1. CSV file loading now reads directly into one text buffer instead of staging through `std::ostringstream`.
2. CSV parsing reserves line, field, and row storage where sizes are known.
3. Pipeline extrapolation writes weighted contributions directly into the caller-owned hot-spot history.
4. Ratio sampling uses binary search for interpolation and avoids allocating intermediate stress vectors.
5. Rainflow sample counting extracts reversals directly from `std::span` rather than copying to `std::vector`.
6. Fixed separate initialization of sampled stress-range bounds in the robustness study.

## Same methodology, post-change

| Samples | Before seconds | After seconds | Before samples/s | After samples/s |
|---:|---:|---:|---:|---:|
| 100 | 0.0099937 | 0.0101374 | 10,006 | 9,864 |
| 1,000 | 0.0093090 | 0.0093393 | 107,423 | 107,074 |
| 10,000 | 0.0169920 | 0.0178247 | 588,512 | 561,019 |
| 100,000 | 0.0951150 | 0.0808762 | 1,051,360 | 1,236,460 |
| 1,000,000 | 0.8822420 | 0.7295040 | 1,133,480 | 1,370,790 |

The final 1M-sample rerun improved by approximately 17.3% (0.1527 seconds).

The smallest case has high timing variance because setup and first-run effects are proportionally significant. The 100,000 and 1,000,000 cases show stable throughput improvements.
