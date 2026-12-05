# Scenario 2 — Linear Extrapolation Only

**Purpose:** Show IIW linear extrapolation with exactly two reference points (0.4t, 1.0t).

**Dataset:** `datasets/synthetic/demo_stress_history.csv`

**Config:** `02_linear_only/assessment.json`

**What to do:**
1. Import `demo_stress_history.csv`.
2. Load `02_linear_only/assessment.json`.
3. Configure thickness 30 mm, VA convention.
4. Select extrapolation: "linear" (uses columns 0.4t and 1.0t only).
5. Validate → Run → View Results.

**What you'll see:**
- Linear hot-spot stress: σHS = (5/3)σ0.4t − (2/3)σ1.0t.
- Exact rational weights 5/3 and −2/3 (sum to 1), not rounded display values.
- Only two reference columns required and validated.

**Key teaching point:** Linear method needs exactly 2 reference columns; missing/extra columns are rejected.
