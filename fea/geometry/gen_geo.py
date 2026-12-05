#!/usr/bin/env python3
"""Generate parametric Gmsh .geo files for the HSA-UQ welded-plate hot-spot study."""
import argparse
import os

L = 200.0; H = 50.0; T = 10.0; WELD_TOE = 30.0; LEG = 8.0
MESH_SIZES = {"coarse": 2.0, "medium": 1.0, "refined": 0.5}
REFERENCE_RATIOS = (0.4, 0.9, 1.0, 1.4)
REFINED_FAR_FIELD_SIZE = 1.0


def geo_body(mesh_size_val, with_fillet):
    lines = []
    lines.append("// HSA-UQ welded plate geometry")
    lines.append(f"// lc={mesh_size_val} fillet={int(with_fillet)}")
    lines.append("")
    lines.append(f"L = {L};")
    lines.append(f"H = {H};")
    lines.append(f"t = {T};")
    lines.append(f"weld_toe = {WELD_TOE};")
    lines.append(f"leg = {LEG};")
    lines.append(f"lc = {mesh_size_val};")
    geometry_size = (
        REFINED_FAR_FIELD_SIZE
        if mesh_size_val == MESH_SIZES["refined"]
        else mesh_size_val
    )
    lines.append(f"lc_geo = {geometry_size};")
    lines.append("")
    lines.append("Mesh.ElementOrder = 2;")
    lines.append("Mesh.RecombineAll = 1;")
    lines.append("Mesh.Algorithm3D = 4;")
    if mesh_size_val == MESH_SIZES["refined"]:
        lines.append(f"Mesh.CharacteristicLengthMax = {REFINED_FAR_FIELD_SIZE};")
    else:
        lines.append("Mesh.CharacteristicLengthMax = lc;")
    lines.append(f"Mesh.CharacteristicLengthMin = lc * 0.25;")
    lines.append("")

    if with_fillet:
        lines.append("// Case A: with weld fillet")
        lines.append("Point(1) = {0, 0, 0, lc_geo};")
        lines.append(f"Point(2) = {{L, 0, 0, lc_geo}};")
        lines.append(f"Point(3) = {{L, H, 0, lc_geo}};")
        lines.append(f"Point(4) = {{weld_toe, H, 0, lc_geo}};")
        lines.append(f"Point(5) = {{weld_toe, H + leg, 0, lc_geo}};")
        lines.append(f"Point(6) = {{weld_toe - leg, H + leg, 0, lc_geo}};")
        lines.append(f"Point(7) = {{weld_toe - leg, H, 0, lc_geo}};")
        lines.append(f"Point(8) = {{0, H, 0, lc_geo}};")
        lines.append("")
        lines.append("Line(1) = {1, 2};")
        lines.append("Line(2) = {2, 3};")
        lines.append("Line(3) = {3, 4};")
        lines.append("Line(4) = {4, 5};")
        lines.append("Line(5) = {5, 6};")
        lines.append("Line(6) = {6, 7};")
        lines.append("Line(7) = {7, 8};")
        lines.append("Line(8) = {8, 1};")
        lines.append("")
        lines.append("Curve Loop(9) = {1, 2, 3, 4, 5, 6, 7, 8};")
        lines.append("Plane Surface(10) = {9};")
    else:
        lines.append("// Case B: without weld fillet")
        lines.append("Point(1) = {0, 0, 0, lc_geo};")
        lines.append(f"Point(2) = {{L, 0, 0, lc_geo}};")
        lines.append(f"Point(3) = {{L, H, 0, lc_geo}};")
        lines.append(f"Point(4) = {{0, H, 0, lc_geo}};")
        lines.append("")
        lines.append("Line(1) = {1, 2};")
        lines.append("Line(2) = {2, 3};")
        lines.append("Line(3) = {3, 4};")
        lines.append("Line(4) = {4, 1};")
        lines.append("")
        lines.append("Curve Loop(9) = {1, 2, 3, 4};")
        lines.append("Plane Surface(10) = {9};")
    lines.append("")

    if mesh_size_val == MESH_SIZES["refined"]:
        lines.append("// Refine around the weld toe and IIW reference points")
        lines.append("Field[1] = Box;")
        lines.append("Field[1].VIn = lc;")
        lines.append(f"Field[1].VOut = {REFINED_FAR_FIELD_SIZE};")
        lines.append("Field[1].XMin = weld_toe - leg;")
        lines.append("Field[1].XMax = weld_toe + 2*t;")
        lines.append("Field[1].YMin = H - leg;")
        lines.append("Field[1].YMax = H + 2*leg;")
        lines.append("Field[1].ZMin = -lc;")
        lines.append("Field[1].ZMax = lc;")
        lines.append("Background Field = 1;")
        lines.append("")

    lines.append("// Extrude along +z by t")
    lines.append("out[] = Extrude {0, 0, t} {")
    lines.append("  Surface{10};")
    lines.append("  Layers{1};")
    lines.append("  Recombine;")
    lines.append("};")
    lines.append("")

    lines.append("// Reference points")
    for i, ratio in enumerate(REFERENCE_RATIOS, start=1):
        lines.append(f"Point({50+i}) = {{weld_toe + {ratio}*t, H, t/2, lc}};")
    lines.append("")

    lines.append("Physical Volume(100) = {1};")
    lines.append("Physical Point(3000) = {51, 52, 53, 54};")
    lines.append("")
    return "\n".join(lines)


def generate_geo(mesh_size, with_fillet, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    tag = "fillet" if with_fillet else "nofillet"
    path = os.path.join(out_dir, f"plate_{tag}_{mesh_size}.geo")
    lc_value = MESH_SIZES[mesh_size]
    with open(path, "w", encoding="utf-8") as f:
        f.write(geo_body(lc_value, with_fillet))
    print(f"  Wrote {path}")
    return path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mesh", choices=list(MESH_SIZES))
    ap.add_argument("--fillet", action="store_true")
    ap.add_argument("--no-fillet", dest="fillet", action="store_false")
    ap.set_defaults(fillet=True)
    ap.add_argument("--out", default="fea/geometry")
    ap.add_argument("--all", action="store_true")
    args = ap.parse_args()
    if args.all:
        for m in MESH_SIZES:
            for f in (True, False):
                print(f"Generating {m} {'fillet' if f else 'nofillet'}...")
                generate_geo(m, f, args.out)
    elif args.mesh:
        generate_geo(args.mesh, args.fillet, args.out)
    else:
        ap.print_help()


if __name__ == "__main__":
    main()
