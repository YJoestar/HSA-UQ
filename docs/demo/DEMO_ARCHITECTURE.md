# HSA-UQ Classroom Demonstration — Architecture

## Component Overview

The classroom demonstration reuses the existing HSA-Q computational engine
without modification. No separate mathematical implementation is created for
the demo.

```
┌─────────────────────────────────────────────────────────────┐
│                   HSA-UQ Desktop Application                │
│                                                             │
│  Overview Page                                              │
│    └── "RUN DEMO" button ───────────────────────────────┐   │
│                                                             │   │
│  ClassroomDemoRunner (C++)                                  │   │
│    ├─ buildDataset()     → Synthetic stress history        │   │
│    ├─ runScenario() ×4   → AssessmentService::run()        │   │
│    ├─ validate()          → Analytical expectation checks   │   │
│    └─ generateReport()    → HTML + Plotly.js report         │   │
│                                                             │   │
│  AssessmentService (C++)                                    │   │
│    ├─ ExtrapolationStrategy (Linear/Quadratic)             │   │
│    ├─ RainflowCounter (Thesis four-point)                  │   │
│    ├─ SNCurve (CA/VA branches)                             │   │
│    ├─ ThicknessCorrection ((tref/t)^nt)                    │   │
│    └─ MinerDamage (Σ n/N)                                  │   │
│                                                             │   │
│  DemoResultsPage (Qt)                                       │   │
│    ├─ Overview tab                                          │   │
│    ├─ Stress histories tab                                  │   │
│    ├─ Extrapolation comparison tab                          │   │
│    ├─ Rainflow tab                                          │   │
│    ├─ S-N curves tab                                        │   │
│    ├─ Miner damage tab                                      │   │
│    ├─ Thickness correction tab                              │   │
│    ├─ Robustness tab                                        │   │
│    ├─ Audit and provenance tab                              │   │
│    └─ FEA mesh study tab (external data status)             │   │
└─────────────────────────────────────────────────────────────┘
```

## Domain Independence

The domain layer (`include/hsa/`, `src/domain/`) has **no dependency on Qt**.
All calculations use only the C++ standard library. The GUI layer
(`src/gui/`) depends on domain types but never contains engineering
calculations.

## Data Flow

1. `ClassroomDemoRunner::buildDataset()` generates the stress history
2. `AssessmentService::run()` executes the full pipeline:
   - Extrapolation → Thickness correction → Rainflow → S-N → Miner damage
   - Robustness study (if enabled)
3. Results are written to CSV, JSON, and HTML
4. `DemoResultsPage` reads results from `AssessmentResult` and displays them

## Threading

The demo runs on the main GUI thread with a wait cursor. For large datasets,
the assessment may block the UI briefly. The `Run Demo` button is disabled
during execution to prevent duplicate runs.
