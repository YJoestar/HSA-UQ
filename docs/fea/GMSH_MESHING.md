# HSA-UQ Gmsh Meshing

## Mesh Generation Approach

Gmsh generates 2D quadrilateral surface meshes of the plate profile, which are then extruded in Python to create 3D hexahedral elements. This approach is used because Gmsh's native 3D hexahedral extrusion with `Recombine` has syntax issues on this platform.

## Mesh Densities (Thesis Chapter 6)

| Mesh Level | Sizing | Elements (no fillet) | Elements (with fillet) |
|------------|--------|---------------------|------------------------|
| Coarse | Nominal 2.0 mm | 2,957 | 3,029 |
| Medium | Nominal 1.0 mm | 11,593 | 11,670 |
| Refined | Local 0.5 mm near weld toe/reference points; 1.0 mm far field | 13,380 | 14,190 |

## Gmsh Settings

```
Mesh.ElementOrder = 1;       # Linear for 2D surface mesh
Mesh.RecombineAll = 1;       # Recombine triangles to quads
Mesh.CharacteristicLengthMax = lc_geo;
Mesh.CharacteristicLengthMin = lc * 0.1;
```

For the refined case, the background box field sets the local size to 0.5 mm
around the weld toe/reference points and 1.0 mm outside that region. It does
not apply a uniform 0.5 mm size to the entire plate.

## 3D Extrusion (Python)

The 2D quadrilateral mesh is extruded along +z by plate thickness (t = 10 mm) to create 3D 27-node hexahedra:

1. Bottom layer nodes: from 2D mesh (z = 0)
2. Top layer nodes: copied at z = t
3. Edge midpoints: computed as averages, shared between adjacent elements
4. Face centers: computed as averages, shared between adjacent elements
5. Body center: computed as average of 8 corners, shared between adjacent elements

## C3D20R Conversion

Gmsh 27-node hexahedron → CalculiX C3D20R:

| Gmsh Position | CalculiX Position | Description |
|--------------|-------------------|-------------|
| 1-8 | 1-8 | Corners |
| 9-12 | 9-12 | Bottom face edge midpoints |
| 13-16 | 13-16 | Top face edge midpoints |
| 17-20 | 17-20 | Vertical edge midpoints |
| 21-27 | (dropped) | Face centers + body center |

The mapping is identity for positions 1-20. Positions 21-27 are dropped because C3D20 has only 20 nodes.

## Node Sharing

Edge midpoints and face centers are shared between adjacent elements using coordinate-based lookup tables. This prevents duplicate nodes at shared edges, which would cause inconsistent displacement values at the same physical location.

## Mesh Quality

All meshes use Gmsh's Blossom recombination algorithm for high-quality quadrilateral surface meshes. The extruded hexahedral elements have:
- Uniform distribution through thickness (1 layer)
- Quadratic order (mid-edge nodes for better accuracy)
- Reduced integration (C3D20R)

## File Locations

- Geometry files: `fea/geometry/plate_*_{coarse,medium,refined}.geo`
- Mesh files: `fea/experiments/run_*/profile.inp`
- CalculiX input files: Project root (`plate_*.inp`)

## Verified With

- Gmsh 4.15.2 (MSYS2 ucrt64)
- All 6 mesh combinations generate successfully
- C3D20R element ordering verified with brick patch test
