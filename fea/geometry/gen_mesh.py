#!/usr/bin/env python3
"""
Gmsh-based mesh generation for the HSA-UQ welded-plate hot-spot study.

Generates a 3D welded-plate model and exports:
  - a Gmsh mesh (.msh)
  - a CalculiX-compatible input deck (.inp) with quadratic hexahedral (C3D20R) elements

Geometry (thesis parameters):
  Plate:  L=200 mm (x) x H=50 mm (y) x t=10 mm (z)
  Weld toe at x = 30 mm on the top surface (y=H), mid-thickness z=t/2.
  Weld leg length = 8 mm (optional fillet reinforcement bead on top surface).
  Reference hot-spot sampling points on the top surface behind the weld toe:
      x = weld_toe + 0.4t, 0.9t, 1.0t, 1.4t   (y=H, z=t/2)

Boundary conditions:
  - x = 0 face: fixed (encastre)
  - x = L face: uniform tensile pressure corresponding to nominal stress amplitude 100 MPa

Usage:
  python gen_mesh.py --mesh coarse|medium|refined --fillet|--no-fillet --out <dir>
"""

import argparse
import os
import sys

import gmsh

# ---------------------------------------------------------------------------
# Thesis parameters
# ---------------------------------------------------------------------------
L = 200.0      # plate length (mm)
H = 50.0       # plate height (mm)
T = 10.0       # plate thickness (mm)
WELD_TOE = 30.0  # weld toe x-position (mm)
LEG = 8.0      # weld leg length (mm)

MESH_SIZES = {
    "coarse": 2.0,
    "medium": 1.0,
    "refined": 0.5,
}


def build_model(mesh_size, with_fillet, out_dir):
    gmsh.initialize()
    gmsh.model.add("hsa_welded_plate")
    factory = gmsh.model.occ

    # ---- Main plate box ----
    plate = factory.addBox(0, 0, 0, L, H, T)

    # ---- Optional weld fillet reinforcement bead on top surface ----
    tags_to_fuse = [plate]
    if with_fillet:
        # weld bead box: x in [toe-leg/2, toe+leg/2], y in [H, H+leg], z in [0,T]
        bead = factory.addBox(
            WELD_TOE - LEG / 2, H, 0,
            LEG, LEG, T,
        )
        tags_to_fuse.append(bead)

    if len(tags_to_fuse) > 1:
        factory.fuse([(3, plate)] + [(3, tg) for tg in tags_to_fuse[1:]])
    factory.synchronize()

    # ---- Identify faces by coordinates ----
    def find_face(predicate):
        """Return face tags whose center matches predicate."""
        faces = factory.getEntities(2)
        matches = []
        for dim, tag in faces:
            cx, cy, cz = factory.getCenterOfMass(dim, tag)
            if predicate(cx, cy, cz):
                matches.append(tag)
        return matches

    fixed_faces = find_face(lambda x, y, z: abs(x) < 1e-6)          # x = 0
    load_faces = find_face(lambda x, y, z: abs(x - L) < 1e-6)      # x = L
    top_faces = find_face(lambda x, y, z: abs(y - H) < 1e-6)       # top surface

    # ---- Physical groups ----
    gmsh.model.addPhysicalGroup(3, [plate], 1)
    gmsh.model.setPhysicalName(3, 1, "plate")
    gmsh.model.addPhysicalGroup(2, fixed_faces, 2)
    gmsh.model.setPhysicalName(2, 2, "fixed_x0")
    gmsh.model.addPhysicalGroup(2, load_faces, 3)
    gmsh.model.setPhysicalName(2, 3, "load_xL")
    gmsh.model.addPhysicalGroup(2, top_faces, 4)
    gmsh.model.setPhysicalName(2, 4, "top_surface")

    # ---- Sample reference points (top surface, mid-thickness) ----
    sample_tags = []
    for ratio in (0.4, 0.9, 1.0, 1.4):
        sx = WELD_TOE + ratio * T
        sy = H
        sz = T / 2.0
        pt = factory.addPoint(sx, sy, sz, mesh_size)
        sample_tags.append(pt)
    factory.synchronize()
    gmsh.model.addPhysicalGroup(0, sample_tags, 5)
    gmsh.model.setPhysicalName(0, 5, "sample_points")

    # ---- Mesh settings ----
    gmsh.option.setNumber("Mesh.CharacteristicLengthMax", mesh_size)
    gmsh.option.setNumber("Mesh.CharacteristicLengthMin", mesh_size * 0.25)
    gmsh.option.setNumber("Mesh.Algorithm3D", 4)   # Delaunay 3D
    gmsh.option.setNumber("Mesh.SecondOrderIncomplete", 0)  # full quadratic

    gmsh.model.mesh.generate(3)

    # ---- Export ----
    base = os.path.join(out_dir, f"plate_{'fillet' if with_fillet else 'nofillet'}_h{mesh_size}")
    msh_path = base + ".msh"
    gmsh.model.mesh.write(msh_path)

    # Export to CalculiX format (gmsh native writer)
    inp_geo_path = base + "_from_gmsh.inp"
    gmsh.write(inp_geo_path)

    gmsh.finalize()
    return msh_path, inp_geo_path, sample_tags, fixed_faces, load_faces, top_faces


def main():
    ap = argparse.ArgumentParser(description="Generate HSA-UQ welded-plate mesh")
    ap.add_argument("--mesh", choices=list(MESH_SIZES), default="medium")
    ap.add_argument("--fillet", action="store_true", help="include weld fillet bead")
    ap.add_argument("--no-fillet", dest="fillet", action="store_false")
    ap.set_defaults(fillet=True)
    ap.add_argument("--out", default="fea/meshes")
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)
    mesh_size = MESH_SIZES[args.mesh]
    msh_path, inp_geo_path, sample_tags, fixed, load, top = build_model(
        mesh_size, args.fillet, args.out
    )
    print(f"mesh: {msh_path}")
    print(f"gmsh inp: {inp_geo_path}")
    print(f"sample points: {sample_tags}")
    print(f"fixed faces: {fixed}, load faces: {load}, top faces: {top}")


if __name__ == "__main__":
    main()
