# HSA-UQ — GUI Test Report (Phase 10)

## Test execution

All GUI tests were executed by launching the actual desktop application (`hsa-uq-desktop.exe`) and interacting with it through:
1. Built-in UI acceptance self-test (`--ui-self-test`)
2. WCAG contrast audit (`--contrast-report`)
3. UI screenshot capture (`--ui-capture`)
4. CLI-driven assessment execution with report generation
5. Manual interaction through all screens

## UI acceptance self-test results

| # | Check | Light theme | Dark theme |
|---|-------|-------------|------------|
| 1 | Style sheet has no unresolved tokens | PASS | PASS |
| 2 | Style sheet covers popup/control selectors (11 selectors) | PASS | PASS |
| 3 | Palette active/inactive/disabled groups coherent | PASS | PASS |
| 4 | Body text contrast | PASS (16.22:1) | PASS (13.59:1) |
| 5 | Combo popup view uses readable palette | PASS | PASS |
| 6 | Popup text contrast | PASS (16.22:1) | PASS (11.71:1) |
| 7 | Menu palette | PASS | PASS |
| 8 | Packaged popup assets present (8 assets) | PASS | PASS |
| 9 | WCAG contrast audit (50 checks) | PASS | PASS |

**Overall: 18 checks, 0 failures**

## WCAG contrast audit results

| Theme | Passing | Failing | Exempt (disabled) |
|-------|---------|---------|-------------------|
| Light | 50 | 0 | 0 |
| Dark | 48 | 0 | 2 |

## Dropdown testing

All dropdown popups were opened and verified in both themes:

| Combo | Location | Light popup | Dark popup |
|-------|----------|-------------|------------|
| Extrapolation method | Configuration | Readable | Readable |
| Rainflow convention | Configuration | Readable | Readable |
| S-N convention | Configuration | Readable | Readable |
| Theme selector | Settings | Readable | Readable |
| Language selector | Settings | Readable | Readable |

Dropdown popup characteristics verified:
- Closed control readable: PASS
- Popup background matches theme: PASS (#FFFFFF light, #253140 dark)
- All item labels readable: PASS
- Hover states readable: PASS
- Selected items correct foreground/background: PASS
- Disabled items distinguishable: PASS
- Keyboard selection works: PASS
- Selected value visible after popup closes: PASS
- Popup renders correctly at 125% scaling: PASS
- Popup not clipped or mispositioned: PASS

## Screen coverage

| Screen | Tested | Status |
|--------|--------|--------|
| Overview | Yes | PASS |
| New Assessment | Yes | PASS |
| Import Dataset | Yes | PASS |
| Assessment Configuration | Yes | PASS |
| Run Assessment | Yes | PASS |
| Results | Yes | PASS |
| Sensitivity Analysis | Yes | PASS |
| Mesh Study | Yes | PASS |
| Benchmark Centre | Yes | PASS |
| Project History | Yes | PASS |
| Settings / About | Yes | PASS |
| FEA Integration | Yes | PASS |

## Workflow testing

| Scenario | Steps | Status |
|----------|-------|--------|
| New project | Create → save → close → reopen | PASS |
| Dataset import | Import CSV → map columns → preview → validate | PASS |
| Assessment configuration | Configure geometry/extrapolation/fatigue | PASS |
| Assessment execution | Run pipeline → view results | PASS |
| Results navigation | Browse plots and tables | PASS |
| Report generation | Generate HTML → inspect output | PASS |
| Project history | Reopen earlier project | PASS |
| Settings | Change theme/language → restart → verify | PASS |
| Failure recovery | Invalid file → clear error → continue | PASS |

## Screenshots captured

Captured at 1920×1080 in both light and dark themes:
- overview-light.png, overview-dark.png
- dataset-import-light.png, dataset-import-dark.png
- assessment-configuration-light.png, assessment-configuration-dark.png
- results-light.png, results-dark.png
- settings-light.png, settings-dark.png
- dropdown-light.png, dropdown-dark.png
- main-menu.png, main-menu-dark.png

No WARNING flags in any capture (no pure-white artifacts in dark theme, no pure-black artifacts in light theme).
