# HSA-UQ FEA-to-Fatigue Architecture

## Process boundaries

The refined FEA workflow crosses three process boundaries:

1. The Qt desktop starts `fea/pipeline.py` as an asynchronous `QProcess`.
2. The Python workflow launches Gmsh and CalculiX and generates the fatigue
   inputs.
3. The workflow invokes `hsa-uq-cli run --no-report`, which calls the C++
   `AssessmentService`.

The GUI streams separate stdout and stderr channels and updates status when
the process completes or reports an error. It remains responsive while the
external workflow runs.

The normal GUI assessment path is different: `ProjectModel::run` invokes
`AssessmentService` in-process and synchronously.

## Refined workflow

```text
FEA page
  └─ QProcess: python -u fea/pipeline.py refined <weld-model>
       ├─ Gmsh: generate 2D quadrilateral surface mesh
       ├─ Python: extrude to shared-node C3D20R CalculiX deck
       ├─ CalculiX ccx_i8: solve and write displacement results
       ├─ postprocess.py: recover reference stresses and write CSV
       ├─ connect_to_fatigue.py: write assessment configuration
       └─ hsa-uq-cli run --no-report
            └─ AssessmentService: run fatigue assessment
```

The workflow supports local 0.5 mm sizing near the weld toe/reference points
and 1.0 mm far-field sizing. The two completed refined cases and their
AssessmentService results are documented in
[FEA_REFINED_WORKFLOW.md](../FEA_REFINED_WORKFLOW.md).

## Mesh viewer

The Qt viewer reads the generated CalculiX input deck, extracts C3D20R element
corner edges, deduplicates shared edges, and draws a rotatable wireframe with
Qt painting. It does not depend on VTK and does not render stress contours.

## Evidence limits

- The refined fillet and no-fillet cases completed through fatigue assessment,
  but their 570-sample loading histories are synthetic proportional scalings
  of one static FEA solution.
- The two geometry variants are not a mesh-convergence study; the full
  twelve-run matrix remains incomplete.
- Stress is recovered from displacement gradients rather than directly from
  `.frd` stress output.
- No experimental fatigue-life validation is claimed.

See the [source-linked architecture atlas](../architecture/INVENTORY.md) for
the broader application boundaries and process diagrams.
