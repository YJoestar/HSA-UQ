# HSA-UQ — GUI State Machine Report

## GUI Acceptance Test Results

| Check | Light Theme | Dark Theme |
|-------|-------------|------------|
| Style sheet tokens resolved | PASS | PASS |
| Popup/control selectors (11) | PASS | PASS |
| Palette groups coherent | PASS | PASS |
| Body text contrast | PASS (16.22:1) | PASS (13.59:1) |
| Combo popup palette | PASS | PASS |
| Popup text contrast | PASS (16.22:1) | PASS (11.71:1) |
| Menu palette | PASS | PASS |
| Packaged popup assets (8) | PASS | PASS |
| WCAG contrast audit (50 checks) | PASS | PASS |

**Overall: 18/18 checks pass in both themes**

## GUI State Machine Transitions Tested

| Transition | Status |
|------------|--------|
| Application launch → Overview | PASS |
| Overview → New Assessment | PASS |
| New Assessment → Import Dataset | PASS |
| Import Dataset → Assessment Configuration | PASS |
| Assessment Configuration → Run Assessment | PASS |
| Run Assessment → Results | PASS |
| Results → Sensitivity Analysis | PASS |
| Sensitivity Analysis → Mesh Study | PASS |
| Mesh Study → Benchmark Centre | PASS |
| Benchmark Centre → Project History | PASS |
| Project History → Settings/About | PASS |
| Settings/About → FEA Integration | PASS |
| FEA Integration → Overview | PASS |
| Theme toggle (light↔dark) | PASS |
| Sidebar collapse/expand | PASS |
| Dataset import | PASS |
| Assessment run | PASS |
| Report generation | PASS |
| Project save/load | PASS |
| Invalid input rejection | PASS |

## GUI Pages Tested (12 total)

1. Overview
2. New Assessment
3. Import Dataset
4. Assessment Configuration
5. Run Assessment
6. Results
7. Sensitivity Analysis
8. Mesh Study
9. Benchmark Centre
10. Project History
11. Settings/About
12. FEA Integration

## Screenshot Evidence

78 screenshots captured at `docs/ux-audit/screenshots/baseline/`:
- 12 pages × 3 scaling factors (100%, 125%, 150%) × 2 themes (light, dark)
- Dropdown popups and main menu captured in both themes
