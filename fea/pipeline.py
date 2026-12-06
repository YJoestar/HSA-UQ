#!/usr/bin/env python3
"""
HSA-UQ FEA Pipeline: Gmsh 2D surface mesh -> Python extrusion -> CalculiX C3D20R.

Uses Gmsh to generate a 2D quadrilateral surface mesh of the plate profile,
then extrudes it in Python to create 3D hexahedral elements with shared nodes.
Writes CalculiX .inp files with C3D20R elements, boundary conditions,
material, loads, and output requests.
"""

import argparse
import subprocess
import os
import sys
import hashlib
import shutil
from datetime import datetime, timezone


def _find_exe(env_var, fallback_names):
    """Locate an executable: env var > PATH > fallback paths."""
    val = os.environ.get(env_var)
    if val and os.path.isfile(val):
        return val
    for name in fallback_names:
        found = shutil.which(name)
        if found:
            return found
    return None


GMSH_EXE = _find_exe("HSA_GMSH_EXE", ["gmsh", "gmsh.exe"])
CCX_EXE = _find_exe("HSA_CCX_EXE", ["ccx_i8", "ccx_i8.exe", "ccx", "ccx.exe"])

if GMSH_EXE is None:
    GMSH_EXE = r"D:\msys\ucrt64\bin\gmsh.exe"
if CCX_EXE is None:
    CCX_EXE = r"D:\msys\ucrt64\bin\ccx_i8.exe"

PLATE_L = 200.0
PLATE_H = 50.0
PLATE_T = 10.0
WELD_TOE = 30.0
WELD_LEG = 8.0
E_MOD = 210000.0
NU = 0.3
NOMINAL_STRESS_MPA = 100.0

MESH_SIZES = {"coarse": 2.0, "medium": 1.0, "refined": 0.5}
REFINED_FAR_FIELD_SIZE = 1.0
REFINEMENT_BOX = {
    "x_min": WELD_TOE - WELD_LEG,
    "x_max": WELD_TOE + 2 * PLATE_T,
    "y_min": PLATE_H - WELD_LEG,
    "y_max": PLATE_H + 2 * WELD_LEG,
}


def run_gmsh(geo_path, out_path):
    cmd = [GMSH_EXE, geo_path, "-2", "-format", "inp", "-o", out_path]
    result = subprocess.run(cmd, text=True, timeout=300)
    return result


def parse_gmsh_inp(inp_path):
    """Parse Gmsh .inp file. Returns nodes dict and quads list."""
    nodes = {}
    quads = []
    in_nodes = False
    in_quads = False

    with open(inp_path, 'r') as f:
        for line in f:
            stripped = line.strip()
            if not stripped:
                continue
            upper = stripped.upper()

            if upper.startswith("*NODE"):
                in_nodes = True
                in_quads = False
                continue
            if upper.startswith("*ELEMENT"):
                in_nodes = False
                if "S4" in upper or "T3D4" in upper or "C3D4" in upper:
                    in_quads = True
                else:
                    in_quads = False
                continue
            if upper.startswith("*"):
                in_nodes = False
                in_quads = False
                continue

            if in_nodes:
                parts = [p.strip() for p in stripped.split(',')]
                tag = int(parts[0])
                x, y = float(parts[1]), float(parts[2])
                nodes[tag] = (x, y, 0.0)

            if in_quads:
                parts = [p.strip() for p in stripped.split(',') if p.strip()]
                if len(parts) >= 5:
                    try:
                        elem_num = int(parts[0])
                        node_ids = [int(p) for p in parts[1:5]]
                        quads.append((elem_num, node_ids))
                    except ValueError:
                        pass

    return nodes, quads


def generate_2d_geo(lc_value, with_fillet, geo_path):
    is_refined = lc_value == MESH_SIZES["refined"]
    geometry_size = REFINED_FAR_FIELD_SIZE if is_refined else lc_value
    lines = []
    lines.append(f"// 2D profile, lc={lc_value}, fillet={with_fillet}")
    lines.append(f"L = {PLATE_L};")
    lines.append(f"H = {PLATE_H};")
    lines.append(f"weld_toe = {WELD_TOE};")
    lines.append(f"leg = {WELD_LEG};")
    lines.append(f"lc = {lc_value};")
    lines.append(f"lc_geo = {geometry_size};")
    lines.append("")
    lines.append("Mesh.ElementOrder = 1;")
    lines.append("Mesh.RecombineAll = 1;")
    lines.append(f"Mesh.CharacteristicLengthMax = lc_geo;")
    lines.append(f"Mesh.CharacteristicLengthMin = lc * 0.1;")
    lines.append("")

    if with_fillet:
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
        lines.append("")
        lines.append("Physical Line(1000) = {8};   // fixed face x=0")
        lines.append("Physical Line(1001) = {2};  // loaded face x=L")
        lines.append("Physical Line(1002) = {3};   // top surface y=H")
        lines.append("Physical Line(1003) = {1}; // bottom surface y=0")
        lines.append("Physical Surface(1010) = {10};  // surface quads")
    else:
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
        lines.append("Physical Line(1000) = {4};  // fixed face x=0")
        lines.append("Physical Line(1001) = {2};  // loaded face x=L")
        lines.append("Physical Line(1002) = {3};   // top surface y=H")
        lines.append("Physical Line(1003) = {1}; // bottom surface y=0")
        lines.append("Physical Surface(1010) = {10};  // surface quads")
    lines.append("")

    if is_refined:
        lines.append("// Local refinement around the weld toe and IIW reference points")
        lines.append("Field[1] = Box;")
        lines.append(f"Field[1].VIn = {lc_value};")
        lines.append(f"Field[1].VOut = {REFINED_FAR_FIELD_SIZE};")
        lines.append(f"Field[1].XMin = {REFINEMENT_BOX['x_min']};")
        lines.append(f"Field[1].XMax = {REFINEMENT_BOX['x_max']};")
        lines.append(f"Field[1].YMin = {REFINEMENT_BOX['y_min']};")
        lines.append(f"Field[1].YMax = {REFINEMENT_BOX['y_max']};")
        lines.append("Field[1].ZMin = -1;")
        lines.append("Field[1].ZMax = 1;")
        lines.append("Background Field = 1;")
        lines.append("")

    with open(geo_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))


def quads_to_hex27(nodes_2d, quads, thickness):
    """
    Extrude 2D quads to 3D 27-node hexahedra (Gmsh ordering).
    Shares edge/face midpoint nodes between adjacent elements via coordinate lookup.
    Returns: nodes_3d (dict), hex27_elements (list of 27 node IDs)
    """
    nodes_3d = dict(nodes_2d)
    next_tag = max(nodes_2d.keys()) + 1

    # Create top layer nodes (shared by construction from 2D nodes)
    top_map = {}
    for ntag, (x, y, z) in nodes_2d.items():
        nodes_3d[next_tag] = (x, y, z + thickness)
        top_map[ntag] = next_tag
        next_tag += 1

    # Coordinate-based lookup tables for sharing midpoint/face nodes
    edge_mid_cache = {}
    face_center_cache = {}
    body_center_cache = {}

    def get_edge_mid(n_a, n_b, z_val):
        nonlocal next_tag
        xa, ya, _ = nodes_3d[n_a]
        xb, yb, _ = nodes_3d[n_b]
        xm, ym = (xa + xb) / 2, (ya + yb) / 2
        key = (round(xm, 6), round(ym, 6), round(z_val, 6))
        if key in edge_mid_cache:
            return edge_mid_cache[key]
        tag = next_tag
        next_tag += 1
        nodes_3d[tag] = (xm, ym, z_val)
        edge_mid_cache[key] = tag
        return tag

    def get_face_center(corner_tags, z_val):
        nonlocal next_tag
        xs = [nodes_3d[t][0] for t in corner_tags]
        ys = [nodes_3d[t][1] for t in corner_tags]
        xm, ym = sum(xs) / 4, sum(ys) / 4
        key = (round(xm, 6), round(ym, 6), round(z_val, 6))
        if key in face_center_cache:
            return face_center_cache[key]
        tag = next_tag
        next_tag += 1
        nodes_3d[tag] = (xm, ym, z_val)
        face_center_cache[key] = tag
        return tag

    def get_body_center(corner_tags):
        nonlocal next_tag
        xs = [nodes_3d[t][0] for t in corner_tags]
        ys = [nodes_3d[t][1] for t in corner_tags]
        zs = [nodes_3d[t][2] for t in corner_tags]
        xm, ym, zm = sum(xs) / 8, sum(ys) / 8, sum(zs) / 8
        key = (round(xm, 6), round(ym, 6), round(zm, 6))
        if key in body_center_cache:
            return body_center_cache[key]
        tag = next_tag
        next_tag += 1
        nodes_3d[tag] = (xm, ym, zm)
        body_center_cache[key] = tag
        return tag

    hex_elements = []
    elem_tag = 1

    for elem_num, (n1, n2, n3, n4) in quads:
        b1, b2, b3, b4 = n1, n2, n3, n4
        t1, t2, t3, t4 = top_map[n1], top_map[n2], top_map[n3], top_map[n4]

        # Edge midpoints (shared between adjacent elements via cache)
        e12 = get_edge_mid(b1, b2, 0.0)
        e23 = get_edge_mid(b2, b3, 0.0)
        e34 = get_edge_mid(b3, b4, 0.0)
        e41 = get_edge_mid(b4, b1, 0.0)
        e56 = get_edge_mid(t1, t2, PLATE_T)
        e67 = get_edge_mid(t2, t3, PLATE_T)
        e78 = get_edge_mid(t3, t4, PLATE_T)
        e85 = get_edge_mid(t4, t1, PLATE_T)
        e15 = get_edge_mid(b1, t1, PLATE_T / 2)
        e26 = get_edge_mid(b2, t2, PLATE_T / 2)
        e37 = get_edge_mid(b3, t3, PLATE_T / 2)
        e48 = get_edge_mid(b4, t4, PLATE_T / 2)

        # Gmsh 27-node hex ordering (positions 1-27):
        # 1-8: corners, 9-12: bottom edges, 13-16: top edges, 17-20: vertical edges
        hex27 = [
            b1, b2, b3, b4, t1, t2, t3, t4,     # 1-8 corners
            e12, e23, e34, e41,                  # 9-12 bottom edges
            e56, e67, e78, e85,                  # 13-16 top edges
            e15, e26, e37, e48,                  # 17-20 vertical edges
        ]
        # Face centers and body center (positions 21-27) - shared via cache
        f_bottom = get_face_center([b1, b2, b3, b4], 0.0)
        f_top = get_face_center([t1, t2, t3, t4], PLATE_T)
        f_front = get_face_center([b1, b2, t2, t1], PLATE_T / 2)
        f_back = get_face_center([b3, b4, t4, t3], PLATE_T / 2)
        f_left = get_face_center([b4, b1, t1, t4], PLATE_T / 2)
        f_right = get_face_center([b2, b3, t3, t2], PLATE_T / 2)
        f_body = get_body_center([b1, b2, b3, b4, t1, t2, t3, t4])

        hex27.extend([f_bottom, f_top, f_front, f_back, f_left, f_right, f_body])

        hex_elements.append((elem_tag, hex27))
        elem_tag += 1

    return nodes_3d, hex_elements


def hex27_to_c3d20(hex27_node_ids):
    """Convert Gmsh 27-node hex to CalculiX C3D20 (drop positions 21-27)."""
    return hex27_node_ids[:20]


def write_ccx_inp(nodes_3d, hex_elements, inp_path):
    load_ux = NOMINAL_STRESS_MPA * PLATE_L / E_MOD

    with open(inp_path, "w") as f:
        f.write("*HEADING\n")
        f.write("HSA-UQ welded plate - C3D20R\n")
        f.write("*NODE\n")
        for tag in sorted(nodes_3d):
            x, y, z = nodes_3d[tag]
            f.write(f"{tag}, {x:.10f}, {y:.10f}, {z:.10f}\n")

        f.write("*ELEMENT, TYPE=C3D20R, ELSET=Eall\n")
        for i, (etag, conn27) in enumerate(hex_elements):
            conn20 = hex27_to_c3d20(conn27)
            all_vals = [etag] + conn20
            for j in range(0, len(all_vals), 16):
                chunk = all_vals[j:j + 16]
                f.write(", ".join(str(c) for c in chunk) + "\n")

        f.write("*ELSET, ELSET=Eall\n")
        for i in range(0, len(hex_elements), 16):
            chunk = [str(hex_elements[i + k][0]) for k in range(min(16, len(hex_elements) - i))]
            f.write(", ".join(chunk) + "\n")

        f.write("*MATERIAL, NAME=steel\n")
        f.write("*ELASTIC\n")
        f.write(f"{E_MOD}, {NU}\n")
        f.write("*SOLID SECTION, ELSET=Eall, MATERIAL=steel\n")

        x_min = min(p[0] for p in nodes_3d.values())
        x_max = max(p[0] for p in nodes_3d.values())

        f.write("*BOUNDARY\n")
        for tag in sorted(nodes_3d):
            x, y, z = nodes_3d[tag]
            if abs(x - x_min) < 1e-9:
                f.write(f"{tag}, 1, 3, 0.0\n")
        for tag in sorted(nodes_3d):
            x, y, z = nodes_3d[tag]
            if abs(x - x_max) < 1e-9:
                f.write(f"{tag}, 1, 1, {load_ux:.10f}\n")

        f.write("*STEP\n")
        f.write("*STATIC\n")
        f.write("*NODE FILE\n")
        f.write("U\n")
        f.write("*EL FILE\n")
        f.write("S\n")
        f.write("*END STEP\n")

    return load_ux


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(8192), b""):
            h.update(chunk)
    return h.hexdigest()


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Generate, solve, post-process, and assess an HSA-UQ FEA case."
    )
    parser.add_argument("mesh", choices=tuple(MESH_SIZES))
    parser.add_argument(
        "weld",
        nargs="?",
        choices=("with_fillet", "without_fillet"),
        default="with_fillet",
    )
    parser.add_argument("--out", help="Output directory (defaults under fea/experiments)")
    parser.add_argument("--cli", help="Path to hsa-uq-cli for the fatigue assessment")
    parser.add_argument(
        "--history",
        choices=("demo", "constant"),
        default="demo",
        help="Proportional fatigue load history",
    )
    args = parser.parse_args(argv)

    mesh_size = args.mesh
    with_fillet = args.weld == "with_fillet"
    lc_value = MESH_SIZES[mesh_size]
    weld_tag = "fillet" if with_fillet else "nofillet"

    repo_root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    run_id = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S_%f")
    default_workdir = os.path.join(
        repo_root, "fea", "experiments", f"run_{mesh_size}_{weld_tag}_{run_id}"
    )
    workdir = os.path.abspath(args.out) if args.out else default_workdir
    os.makedirs(workdir, exist_ok=True)

    print(f"HSA-UQ FEA: {mesh_size}, {'fillet' if with_fillet else 'nofillet'}")
    print(f"Workdir: {workdir}")

    # Step 1: Generate 2D geo
    geo_path = os.path.join(workdir, "profile.geo")
    generate_2d_geo(lc_value, with_fillet, geo_path)

    # Step 2: Run Gmsh for 2D mesh
    msh_path = os.path.join(workdir, "profile.inp")
    result = run_gmsh(geo_path, msh_path)
    print(f"Gmsh exit: {result.returncode}")
    if result.returncode != 0:
        raise SystemExit(f"Gmsh failed with exit code {result.returncode}")
    if not os.path.isfile(msh_path) or os.path.getsize(msh_path) == 0:
        raise SystemExit(f"Gmsh did not create a mesh: {msh_path}")

    # Step 3: Parse 2D mesh
    nodes_2d, quads = parse_gmsh_inp(msh_path)
    print(f"Parsed {len(nodes_2d)} nodes, {len(quads)} quads")

    # Step 4: Extrude to 3D hexahedra
    nodes_3d, hex_elements = quads_to_hex27(nodes_2d, quads, PLATE_T)
    print(f"Extruded: {len(nodes_3d)} 3D nodes, {len(hex_elements)} hexahedra")

    # Step 5: Write CalculiX .inp
    inp_path = os.path.join(workdir, "model.inp")
    load_ux = write_ccx_inp(nodes_3d, hex_elements, inp_path)
    print(f"CCX input: {inp_path}")
    print(f"Load ux = {load_ux:.6f} mm")

    # Step 6: Run CalculiX
    print("Running CalculiX...")
    cmd = [CCX_EXE, "-i", "model"]
    result = subprocess.run(cmd, timeout=300, cwd=workdir)
    print(f"CalculiX exit: {result.returncode}")
    if result.returncode != 0:
        raise SystemExit(f"CalculiX failed with exit code {result.returncode}")

    # Check outputs
    for ext in [".frd", ".dat", ".sta", ".cvg"]:
        path = os.path.join(workdir, f"model{ext}")
        if os.path.exists(path):
            sz = os.path.getsize(path)
            print(f"  {ext}: {sz} bytes")
        else:
            print(f"  {ext}: missing")

    frd_path = os.path.join(workdir, "model.frd")
    if not os.path.isfile(frd_path) or os.path.getsize(frd_path) <= 100:
        raise SystemExit("CalculiX did not produce a usable FRD results file")

    print(f"SHA-256: {sha256_file(inp_path)[:16]}...")

    postprocess_script = os.path.join(os.path.dirname(__file__), "postprocess.py")
    print("Extracting weld-toe stress history...", flush=True)
    result = subprocess.run(
        [sys.executable, "-u", postprocess_script, workdir], cwd=repo_root
    )
    if result.returncode != 0:
        raise SystemExit(f"FEA post-processing failed with exit code {result.returncode}")

    fatigue_script = os.path.join(os.path.dirname(__file__), "connect_to_fatigue.py")
    command = [
        sys.executable,
        "-u",
        fatigue_script,
        workdir,
        "--history",
        args.history,
    ]
    if args.cli:
        command.extend(["--cli", os.path.abspath(args.cli)])
    print("Running HSA-UQ fatigue assessment...", flush=True)
    result = subprocess.run(command, cwd=repo_root)
    if result.returncode != 0:
        raise SystemExit(f"Fatigue assessment failed with exit code {result.returncode}")

    print(f"Complete FEA-to-fatigue workflow succeeded: {workdir}")


if __name__ == "__main__":
    main()
