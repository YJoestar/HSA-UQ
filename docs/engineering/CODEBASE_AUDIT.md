# HSA-UQ Codebase Audit

## Repository state

- Branch: `main`
- Baseline commit: `1c42543ccaced5cd0a33cddc92ce6f1a4580c680`
- The working tree was dirty before this pass.
- Existing FEA solver experiments and local untracked work were preserved.
- No branch switch, reset, clean, force-push, or history rewrite was performed.

## Target graph

- Library: `hsa_core`
- Applications: `hsa-uq-cli`, `hsa-uq-desktop`
- Unit target: `hsa-uq-tests`
- QA targets: smoke/full, combinatorial, fault, performance, and soak runners
- External dependencies: Qt 6, GoogleTest, CLI11, nlohmann/json
- External tools: Gmsh and CalculiX are runtime-detected and not compile-time dependencies.

## Architecture

The project uses a domain/application/infrastructure/reporting split under `src/`, with public headers in `include/hsa/`. Qt code is isolated from the domain core. The CLI and GUI both use `hsa_core`.

## Findings addressed

- CSV loading staged file contents through a string-stream buffer and copied lines/fields without reservation.
- Pipeline extrapolation repeated allocation of one stress-history vector per reference ratio.
- Ratio sampling performed linear search and copied exact-column data.
- Rainflow sample counting converted spans into a temporary vector before reversal extraction.
- A robustness stress-range aggregation field used the damage initialization flag.

## Cleanup evidence

No source or test file was removed. Existing FEA artifacts and scripts are research evidence or executable inputs, not disposable build debris. The primary `.gitignore` corruption was replaced with a clean, conventional version.
