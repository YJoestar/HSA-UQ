# HSA-UQ Performance Baseline

## Environment

| Item | Measurement |
|---|---|
| OS | Windows 11 Home, version 26200, x64 |
| CPU | Intel Core i7-14700HX |
| RAM | 31.7 GB |
| Compiler | g++ 16.2.0, MSYS2 UCRT64 |
| CMake | 4.5.1 |
| Qt | 6.12.1 |
| Build | Release, Ninja |

## Method

The existing `hsa-qa-performance` executable generated deterministic synthetic CSV data at 100, 1,000, 10,000, 100,000, and 1,000,000 samples. Each reported result ran the configuration load, CSV load, stress-dataset construction, and assessment pipeline. Measurements used `std::chrono`; the executable ran once as a pre-change baseline.

The synthetic benchmark measures software throughput only. It is not FEA-derived or experimental fatigue evidence.

## Baseline

| Samples | Seconds | Samples/second |
|---:|---:|---:|
| 100 | 0.0099937 | 10,006 |
| 1,000 | 0.0093090 | 107,423 |
| 10,000 | 0.0169920 | 588,512 |
| 100,000 | 0.0951150 | 1,051,360 |
| 1,000,000 | 0.8822420 | 1,133,480 |
