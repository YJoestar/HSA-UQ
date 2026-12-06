# HSA-UQ Mesh and Physical Groups

**Generated:** 2026-12-06
**Status:** Implemented

---

## 1. Physical Groups

The welded specimen geometry defines the following physical groups for downstream meshing and solver-deck generation:

| Group | Type | Entities | Usage |
|-------|------|----------|-------|
| `base_plate` | Volume | Web plate volume | Mesh domain, material assignment |
| `joined_plate` | Volume | Flange plate volume | Mesh domain, material assignment |
| `weld_volume` | Volume | Fillet weld volume | Mesh domain (with fillet config only) |
| `loaded_surface` | Surface | Top face of flange | CalculiX *DLOAD (pressure) or *CLOAD |
| `fixed_surface` | Surface | Bottom face of web | CalculiX *BOUNDARY (encastre) |
| `weld_toe` | Line | Weld toe reference line | Hot-spot stress sampling reference |

---

## 2. Mesh Density Levels

Per thesis Chapter 6, Section 6.4:

| Level | Characteristic Size | Approximate Elements |
|-------|--------------------|----------------------|
| Coarse | 2 mm | ~500–1,000 |
| Medium | 1 mm | ~4,000–8,000 |
| Refined | 0.5 mm | ~32,000–64,000 |

Element counts are approximate and depend on the weld representation (with/without fillet) and Gmsh's meshing algorithm.

---

## 3. Element Formulation

### Thesis Requirement
- Quadratic hexahedral elements with reduced integration
- CalculiX type: C3D20R (20-node quadratic hexahedron)
- Nodal extrapolation from integration points for stress recovery

### Current Implementation
Gmsh default mesh generation produces:
- **C3D4:** 4-node linear tetrahedral elements (default)
- **C3D8:** 8-node linear hexahedral elements (with recombination)
- **C3D20R:** 20-node quadratic hexahedral elements (with transfinite meshing + recombination)

The mesh viewer supports all three element types:
- C3D4: Wireframe surface rendering (edge lines)
- C3D8/C3D20R: Surface triangles + edge rendering

**To generate C3D20R elements**, the `.geo` file requires transfinite meshing:
```
Mesh.Algorithm = 3;
Transfinite Curve {*} = n;
Transfinite Surface {*} = n;
Recombine Surface {*};
Transfinite Volume {*} = n;
```

This is a planned enhancement — the current default uses tetrahedral elements for robust meshing of the welded joint geometry.

---

## 4. Meshability Verification

The welded-plate `.geo` file was verified with Gmsh 4.15.2:

| Check | Result |
|-------|--------|
| Geometry parses without errors | PASS |
| 3D mesh generation succeeds | PASS |
| .inp file with *NODE and *ELEMENT sections | PASS |
| Valid solid volumes | PASS |
| No duplicate volumes | PASS |
| Physical groups defined | PASS |
| STEP export (planned, not yet verified) | — |

---

## 5. Generation Commands

```bash
# Generate mesh with weld fillet (default withWeld = 1)
gmsh welded_plate.geo -3 -o welded_plate_with_fillet.inp

# Generate mesh without weld fillet (set withWeld = 0 first)
gmsh welded_plate.geo -3 -o welded_plate_without_fillet.inp
```

Output files:
- `.inp` — CalculiX input deck (loadable by HSA-UQ mesh viewer)
- `.msh` — Gmsh native mesh format

---

## 6. Downstream Use

Physical groups are designed for:

1. **Meshing:** Each volume gets its own mesh domain; shared surfaces ensure conformal meshing at interfaces
2. **Solver deck generation:** `fixed_surface` → *BOUNDARY, `loaded_surface` → *CLOAD/*DLOAD
3. **Hot-spot stress extraction:** `weld_toe` line defines sampling reference positions at 0.4t, 0.9t, 1.0t, 1.4t behind the weld toe
4. **Visualization:** Mesh viewer renders each physical group as selectable display elements

---