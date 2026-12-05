# Scenario 3 — Quadratic Extrapolation Only

**Purpose:** Show IIW quadratic extrapolation with three reference points (0.4t, 0.9t, 1.4t).

**Dataset:** `datasets/synthetic/demo_stress_history.csv`

**Config:** `03_quadratic_only/assessment.json`

**What to do:**
1. Import `demo_stress_history.csv`.
2. Load `03_quadratic_only/assessment.json`.
3. Configure thickness 30 mm, VA convention.
4. Select extrapolation: "quadratic" (uses columns 0.4t, 0.9t, 1.4t).
5. Validate → Run → View Results.

**What you'll see:**
- Quadratic hot-spot stress: σHS = (63/25)σ0.4t − (56/25)σ0.9t + (18/25)σ1.4t.
- Exact rational weights 63/25, −56/25, 18/25 (sum to 1).
- Only three reference columns required and validated.

**Key teaching point:** Quadratic method needs exactly 3 reference columns; 2 or 4 columns would be rejected for this method.
