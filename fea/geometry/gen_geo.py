#!/usr/bin/env python3
"""
Generate concrete Gmsh .geo files for the HSA-UQ welded-plate study.

All parameters are substituted as literals (no .geo variables), avoiding
Gmsd .geo variable evaluation quirks. Outputs a single plate volume with
physical surfaces for BCs, plus sample reference points.

Usage:
  python gen_geo.py --mesh coarse|medium|refined --fillet|--no-fillet --out fea/geometry
"""

import argparse
import os

L = 200.0      # plate length (mm)
H = 50.0       # plate height (mm)
T = 10.0       # plate thickness (mm)
WELD_TOE = 30.0
LEG = 8.0      # weld leg length

MESH_SIZES = {"coarse": 2.0, "medium": 1.0, "refined": 0.5}


def geo_body(mesh_size, with_fillet):
    lines = []
    lines.append("// HSA-UQ welded plate mesh geometry (auto-generated)")
    lines.append(f"// mesh_size={mesh_size} fillet={with_fillet}")
    lines.append(f"// plate {L}x{H}x{T}, weld_toe={WELD_TOE}, leg={LEG}")
    lines.append("")

    # Main plate corners
    lines.append("p1 = newp; Point(p1) = {0, 0, 0, %g};" % mesh_size)
    lines.append("p2 = newp; Point(p2) = {%g, 0, 0, %g};" % (L, mesh_size))
    lines.append("p3 = newp; Point(p3) = {%g, %g, 0, %g};" % (L, H, mesh_size))
    lines.append("p4 = newp; Point(p4) = {0, %g, 0, %g};" % (H, mesh_size))
    lines.append("p5 = newp; Point(p5) = {0, 0, %g, %g};" % (T, mesh_size))
    lines.append("p6 = newp; Point(p6) = {%g, 0, %g, %g};" % (L, T, mesh_size))
    lines.append("p7 = newp; Point(p7) = {%g, %g, %g, %g};" % (L, H, T, mesh_size))
    lines.append("p8 = newp; Point(p8) = {0, %g, %g, %g};" % (H, T, mesh_size))
    lines.append("")

    # Lines
    lines.append("l1 = newl; Line(l1) = {p1, p2};")
    lines.append("l2 = newl; Line(l2) = {p2, p3};")
    lines.append("l3 = newl; Line(l3) = {p3, p4};")
    lines.append("l4 = newl; Line(l4) = {p4, p1};")
    lines.append("l5 = newl; Line(l5) = {p5, p6};")
    lines.append("l6 = newl; Line(l6) = {p6, p7};")
    lines.append("l7 = newl; Line(l7) = {p7, p8};")
    lines.append("l8 = newl; Line(l8) = {p8, p5};")
    lines.append("l9 = newl; Line(l9) = {p1, p5};")
    lines.append("l10 = newl; Line(l10) = {p2, p6};")
    lines.append("l11 = newl; Line(l11) = {p3, p7};")
    lines.append("l12 = newl; Line(l12) = {p4, p8};")
    lines.append("")

    # Front face + extrude to plate volume
    lines.append("s1 = news; Plane Surface(s1) = {l1, l2, l3, l4};")
    lines.append("newv; Volume{100} = Extrude {0, 0, %g} { Surface{s1}; };" % T)
    lines.append("")

    # Optional weld fillet bead as a second box fused to plate
    if with_fillet:
        x0 = WELD_TOE - LEG / 2
        x1 = WELD_TOE + LEG / 2
        lines.append("// weld fillet bead")
        lines.append("bp1 = newp; Point(bp1) = {%g, %g, 0, %g};" % (x0, H, mesh_size))
        lines.append("bp2 = newp; Point(bp2) = {%g, %g, 0, %g};" % (x1, H, mesh_size))
        lines.append("bp3 = newp; Point(bp3) = {%g, %g, 0, %g};" % (x1, H + LEG, mesh_size))
        lines.append("bp4 = newp; Point(bp4) = {%g, %g, 0, %g};" % (x0, H + LEG, mesh_size))
        lines.append("bp5 = newp; Point(bp5) = {%g, %g, %g, %g};" % (x0, H, T, mesh_size))
        lines.append("bp6 = newp; Point(bp6) = {%g, %g, %g, %g};" % (x1, H, T, mesh_size))
        lines.append("bp7 = newp; Point(bp7) = {%g, %g, %g, %g};" % (x1, H + LEG, T, mesh_size))
        lines.append("bp8 = newp; Point(bp8) = {%g, %g, %g, %g};" % (x0, H + LEG, T, mesh_size))
        lines.append("")
        lines.append("bl1 = newl; Line(bl1) = {bp1, bp2};")
        lines.append("bl2 = newl; Line(bl2) = {bp2, bp3};")
        lines.append("bl3 = newl; Line(bl3) = {bp3, bp4};")
        lines.append("bl4 = newl; Line(bl4) = {bp4, bp1};")
        lines.append("bl5 = newl; Line(bl5) = {bp5, bp6};")
        lines.append("bl6 = newl; Line(bl6) = {bp6, bp7};")
        lines.append("bl7 = newl; Line(bl7) = {bp7, bp8};")
        lines.append("bl8 = newl; Line(bl8) = {bp8, bp5};")
        lines.append("bl9 = newl; Line(bl9) = {bp1, bp5};")
        lines.append("bl10 = newl; Line(bl10) = {bp2, bp6};")
        lines.append("bl11 = newl; Line(bl11) = {bp3, bp7};")
        lines.append("bl12 = newl; Line(bl12) = {bp4, bp8};")
        lines.append("")
        lines.append("bs1 = news; Plane Surface(bs1) = {bl1, bl2, bl3, bl4};")
        lines.append("newv; Volume{101} = Extrude {0, 0, %g} { Surface{bs1}; };" % T)
        lines.append("BooleanFuse = { Volume{100, 101}; Delete; };")
        lines.append("")

    # Sample reference points on top surface, mid-thickness
    lines.append("// sample reference points (top surface, z=t/2)")
    for i, ratio in enumerate((0.4, 0.9, 1.0, 1.4), start=1):
        sx = WELD_TOE + ratio * T
        lines.append("sp%d = newp; Point(sp%d) = {%g, %g, %g, %g};" % (i, i, sx, H, T / 2.0, mesh_size))
    lines.append("")

    # Mesh settings: recombine surface tris into quads, then extrude -> hexahedra
    lines.append("Mesh.CharacteristicLengthMax = %g;" % mesh_size)
    lines.append("Mesh.CharacteristicLengthMin = %g;" % (mesh_size * 0.25))
    lines.append("Mesh.Algorithm2D = 6;")        # frontal-delaunay for quads
    lines.append("Mesh.RecombineAll = 1;")       # recombine tris -> quads
    lines.append("Mesh.SecondOrderIncomplete = 0;")  # full quadratic (20-node hex)
    lines.append("")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mesh", choices=list(MESH_SIZES), required=True)
    ap.add_argument("--fillet", action="store_true")
    ap.add_argument("--no-fillet", dest="fillet", action="store_false")
    ap.set_defaults(fillet=True)
    ap.add_argument("--out", default="fea/geometry")
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)
    mesh_size = MESH_SIZES[args.mesh]
    tag = "fillet" if args.fillet else "nofillet"
    path = os.path.join(args.out, f"plate_{tag}_{args.mesh}.geo")
    with open(path, "w") as f:
        f.write(geo_body(mesh_size, args.fillet))
    print(path)


if __name__ == "__main__":
    main()
