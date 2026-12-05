# HSA-UQ Classroom Demonstration — Known Limitations

## No Finite-Element Analysis

The classroom demonstration uses a synthetic analytical stress field generated
by the formula σ(x/t,t) = a(t) + b(t)·(x/t) + c(t)·(x/t)². No CalculiX
solver, no Gmsh mesh, and no finite-element model is used. The demonstration
does not and cannot present FEA results.

If genuine FEA results are available, they can be imported as a separate CSV
dataset and assessed through the normal HSA-UQ workflow. The demonstration
does not substitute synthetic data for FEA results.

## No Experimental Validation

No experimental fatigue test data is used or implied. All damage values are
computed from synthetic stress histories using the IIW S-N methodology. The
demonstration does not claim physical validation.

## Deterministic Sensitivity Is Not Probabilistic Uncertainty

The robustness study recalculates extrapolation weights for perturbed reference
distances and samples downstream damage. This is a **deterministic sensitivity
study**, not a rigorous interval bound and not probabilistic uncertainty
propagation. The report explicitly states this distinction.

## Miner Damage Is Not Physical Failure

D = Σ(ni/Ni) is a codified design index used by IIW hot-spot assessment. D ≥ 1
is a conventional threshold for design checking, not a universal physical
failure threshold. The demonstration does not claim that D ≥ 1 means the weld
will fail.

## No General FEA Solver

HSA-UQ does not implement a finite-element solver. It processes exported stress
histories from external solvers. The classroom demonstration uses synthetic
data because no FEA results are bundled with the application.

## No Weld-Root or Effective Notch Assessment

HSA-UQ implements structural hot-spot stress assessment (IIW type "a") only.
Weld-root fatigue, effective notch stress, and multiaxial critical-plane
fatigue are not implemented.

## GUI Responsiveness

The demonstration runs on the main GUI thread. For very large datasets, the
application may appear unresponsive during computation. The Run Demo button is
disabled during execution to prevent duplicate runs.

## Determinism Scope

Determinism is guaranteed for the same binary on the same platform. Cross-platform
byte-identical results are not guaranteed due to floating-point
implementation differences. The demonstration reports the compiler and build
type used.

## No Universal Applicability

The demonstration uses FAT = 90 MPa, m1 = 3, m2 = 5, plate thickness = 30 mm,
and a specific block-program stress history. Results are specific to this
configuration and do not generalize to other geometries, materials, or loading
conditions without re-assessment.
