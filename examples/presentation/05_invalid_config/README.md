# Scenario 5 — Invalid Configuration (Rejection Demo)

**Purpose:** Show that HSA-UQ rejects invalid inputs rather than silently supplying defaults.

**Config:** `05_invalid_config/assessment.json` (intentionally broken)

**What to do:**
1. Open HSA-UQ desktop.
2. Attempt to load `05_invalid_config/assessment.json`.
3. Observe the validation error messages.

**What you'll see (expected rejections):**
- Invalid schema version `9.9` (only `1.0` accepted).
- Negative plate thickness `-5.0` mm (must be positive).
- Unsupported hot-spot type `b` (only type "a" supported).
- Empty stress column mapping (at least one column required).
- Secondary slope `m2=2.0` must exceed `m1=3.0`.

**Key teaching point:** The software rejects invalid inputs with clear, actionable errors — it never silently fills in missing scientific parameters.
