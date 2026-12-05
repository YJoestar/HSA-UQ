# Scenario 4 — Constant-Amplitude (CA) Convention

**Purpose:** Contrast CA vs VA S-N conventions using the same history.

**Dataset:** `datasets/synthetic/demo_stress_history.csv`

**Config:** `04_ca_convention/assessment.json`

**What to do:**
1. Import `demo_stress_history.csv`.
2. Load `04_ca_convention/assessment.json`.
3. Configure thickness 30 mm, **CA convention** (note: not VA).
4. Select extrapolation: "linear".
5. Validate → Run → View Results → compare with Scenario 1 (VA).

**What you'll see:**
- CA convention uses the primary S-N branch only.
- Constant-amplitude fatigue-limit plateau: ranges below the fatigue limit contribute zero damage.
- Damage result is typically lower than the VA scenario for the same history.

**Key teaching point:** CA and VA conventions are never mixed. CA has a fatigue-limit plateau; VA has a secondary branch below the knee.
