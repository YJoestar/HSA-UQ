# HSA-UQ Geometry Parameters

**Generated:** 2026-12-06
**Status:** Implemented

---

## 1. Parameter Summary

| Parameter | Symbol | Value | Unit | Source |
|-----------|--------|-------|------|--------|
| Plate thickness | t | 10 | mm | Thesis-documented |
| Weld leg length | wl | 8 | mm | Thesis-documented |
| Plate width | w | 100 | mm | Demonstration default |
| Plate height | h | 200 | mm | Demonstration default |
| Young's modulus | E | 210000 | MPa | Thesis-documented |
| Poisson ratio | ν | 0.3 | — | Thesis-documented |
| Nominal stress amplitude | σ_nom | 100 | MPa | Thesis-documented |

---

## 2. Documented vs Assumed Values

### Thesis-Documented (verified against research document)

- **Plate thickness (10 mm):** Documented in thesis Chapter 6, Section 6.3
- **Weld leg length (8 mm):** Documented in thesis Chapter 6, Section 6.3
- **Young's modulus (210 GPa):** Documented material property
- **Poisson ratio (0.3):** Documented material property
- **Nominal axial stress amplitude (100 MPa):** Documented loading condition
- **Boundary conditions (fixed end, loaded end):** Documented in thesis
- **Mesh density levels (~2, 1, 0.5 mm):** Documented in thesis Chapter 6, Section 6.4
- **Element formulation (quadratic hexahedral, reduced integration):** Documented
- **Sampling positions (0.4t, 0.9t, 1.0t, 1.4t):** Documented in thesis

### Demonstration Defaults (explicitly labelled)

- **Plate width (100 mm):** Not specified in thesis; selected for reasonable specimen proportions
- **Plate height (200 mm):** Not specified in thesis; selected to provide adequate weld-toe sampling region

---

## 3. Derived Parameters

| Parameter | Formula | Value | Unit |
|-----------|---------|-------|------|
| Weld hypotenuse | √2 × weldLeg | 11.31 | mm |
| Weld cross-section area | 0.5 × weldLeg² | 32 | mm² |
| Web cross-section area | plateWidth × plateThickness | 1000 | mm² |
| Flange cross-section area | plateWidth × plateThickness | 1000 | mm² |

---

## 4. Parameter Editability

The `.geo` file is parametric — all parameters are defined as Gmsh variables at the top of the file:

```
plateThickness = 10.0;
plateWidth = 100.0;
plateHeight = 200.0;
weldLeg = 8.0;
withWeld = 1;
```

Users can edit these values directly in `welded_plate.geo` and regenerate the mesh with Gmsh. The mesh viewer loads the generated `.inp` file, so any parameter change is reflected immediately upon regeneration.

**Editable parameters via Gmsh .geo:**
- Plate thickness, width, height
- Weld leg length
- Weld representation (with/without fillet)

**Not yet editable via GUI:**
- All parameters require editing the `.geo` file and re-running Gmsh
- A GUI parameter editor is a planned enhancement (P2 priority)