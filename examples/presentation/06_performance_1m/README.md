# Scenario 6 — Performance Benchmark (1,000,000 samples)

**Purpose:** Demonstrate the thesis performance target: 1M samples processed in under 5 seconds.

**Dataset:** `datasets/perf/perf_1m_stress_history.csv` (1M samples, ~54 MB)

**Config:** `06_performance_1m/assessment.json`

**What to do:**
1. Import `perf_1m_stress_history.csv` (may take a moment due to file size).
2. Load `06_performance_1m/assessment.json`.
3. Configure thickness 30 mm, VA convention.
4. Select extrapolation: "comparison" (linear + quadratic).
5. Run → View Results.

**What you'll see:**
- Complete assessment (CSV load + validation + extrapolation + rainflow + S-N + Miner damage) completes well under 5 seconds.
- Rainflow cycle histogram from 1M samples.
- HTML report generated offline.

**Measured result:** Complete assessment compute pipeline ≈1.3 seconds (≈3.8× margin under the 5 s thesis target).

**Key teaching point:** Performance is measured, not assumed. The O(n) stack-based rainflow algorithm (not O(n²)) makes 1M-sample processing practical.
