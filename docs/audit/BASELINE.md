# HSA-UQ — Audit Baseline

Recorded at the start of the comprehensive code audit, debugging, optimization and QA effort.

## Repository state (initial)

| Item | Value |
|------|-------|
| Branch | `main` (only local branch) |
| Remote | `origin` → https://github.com/YJoestar/HSA-UQ.git |
| Sync status | Up to date with `origin/main` |
| Latest commit | `5b7902a` feat(ui): complete visual redesign with centralized theme system |
| Working tree | Clean (no staged or unstaged modifications) |
| Untracked files | `CQ/`, `datasets/perf/`, `docs/ui/widget-dump.txt`, `examples/perf/`, `scripts/python/gen_perf_csv.py` (benchmark/debug artifacts, intentionally untracked) |
| Previous milestone commits | `11dfd0a`, `2364bac`, `a575f73`, `96ebb83`, `5a717b1`, `53348f9`, `09ae8f5`, `b0714b5`, `e3e411b`, `bf82dd4`, `90d230b`, `b0174d5`, `39f1c2a`, `546ed2b` |

## Audit constraints

- Do not delete existing work.
- Do not execute `git reset --hard`.
- Do not execute `git clean -fd`.
- Do not force-push.
- Do not overwrite user modifications.
- Do not replace the current architecture without justification.
- Do not remove tests to make the project pass.

## Audit branches

None created yet. Fixes will be committed to `main` as logical, tested milestones.
