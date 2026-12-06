# HSA-UQ 3D Viewer Workflow

**Generated:** 2026-12-06
**Status:** Implemented

---

## 1. Overview

The HSA-UQ 3D viewer (MeshViewerDialog / FeaViewport) is an OpenGL-based viewport for visualizing welded-plate specimen geometry, mesh, and solver results. It is accessed through the FEA Integration page.

---

## 2. Entry Points

| Entry Point | Location | Action |
|-------------|----------|--------|
| "View 3D mesh..." button | FEA Integration page | Open .inp/.frd file via file dialog |
| "Load Example Welded Specimen" button | FEA Integration page | Generate welded plate geometry via Gmsh, load into viewer |
| "View 3D Results" button | History page (FEA results rows) | Open .frd results file from a completed mesh study |

---

## 3. Viewer Modes

The viewer supports three distinct viewing states:

### A. Geometry Preview (.inp file, no results)
- Displays actual CAD geometry from the CalculiX input deck
- No FEA results are implied
- Neutral gray coloring for all surfaces
- Weld and plates distinguishable by geometry
- State label: "Geometry loaded"

### B. Mesh Preview (.inp file with mesh data)
- Displays actual Gmsh-generated 3D mesh
- Shows real node and element statistics
- Wireframe edges visible
- Surface triangles for hexahedral elements
- State label: "Mesh generated"

### C. Solver Results (.frd file)
- Displays actual CalculiX-generated fields
- Stress contours (von Mises, Sxx, Syy, etc.)
- Displacement magnitude and components
- Only when genuine solver fields exist and are validated
- State label: "Results loaded" or "Solver failed"

---

## 4. Viewer Controls

| Control | Input | Description |
|---------|-------|-------------|
| Rotate | Left mouse drag | Orbit around model center |
| Pan | Right mouse drag | Move model in screen plane |
| Zoom | Mouse wheel | Dolly in/out |
| Fit model | Automatic on load | Camera fits bounding box |
| Isometric view | Toolbar button | Standard 3D view |
| Top/Front/Side view | Toolbar buttons | Orthographic projections |
| Wireframe toggle | Toolbar button | Show edges only |
| Deformation scale | Slider | Exaggerate displacement display |
| Display mode | Dropdown | Geometry / Mesh / Stress / Displacement |

---

## 5. Welded Specimen Display

When viewing the welded-plate specimen:

- **Solid shaded geometry** with distinguishable plate and weld surfaces
- **Visible weld beads** as triangular prism volume between plates
- **Clear weld-toe locations** at the plate-weld intersection
- **Weld-root visibility** along flange bottom and web side
- **XYZ axes** and orientation marker
- **Model dimensions** in millimetres
- **Fit-to-view** — camera automatically fits the specimen on load
- **Correct relative scale** — all dimensions in mm

---

## 6. Weld Representation Modes

Two model configurations are available via the weld model combo box on the FEA Integration page:

| Mode | Geometry | Use Case |
|------|----------|----------|
| With weld fillet | Plates + fillet weld volume | Actual welded joint with weld bead |
| Without weld fillet | Plates only, touching at interface | Weld represented implicitly (experimental factor) |

Both configurations use identical plate geometry for comparability.

---

## 7. Evidence State Labels

The viewer displays an honest state label:

| State | Meaning |
|-------|---------|
| Geometry loaded | .inp file loaded, geometry visible |
| Mesh generated | Mesh data present, elements visible |
| Solver not run | No .frd results available |
| Results loaded | .frd results parsed and validated |
| Solver failed | Solver execution failed, no results |
| Results unavailable | Results file missing or corrupt |

---

## 8. Technical Details

### Rendering
- OpenGL 3.3 Core Profile
- Vertex arrays with position, normal, color per vertex
- Jet colormap for stress visualization (t=0 → blue, t=0.5 → green, t=1 → red)
- Neutral gray (192,192,192) for geometry-only or no-data modes
- Depth buffering enabled

### Supported File Formats
- **.inp** — CalculiX input deck (*NODE, *ELEMENT sections)
- **.frd** — CalculiX results file (parseFrdFull for stress/displacement data)

### Element Support
- C3D4 (4-node tetrahedron): Wireframe surface
- C3D8 (8-node hexahedron): Surface triangles + edges
- C3D20R (20-node quadratic hex): Surface triangles + edges

---

## 9. Camera Behavior

- Automatic fit-to-view on model load (bounding box computed from node positions)
- Isometric default orientation
- Zoom limits prevent model from becoming microscopic or clipped
- Pan is constrained to model plane
- Reset camera returns to isometric view

---