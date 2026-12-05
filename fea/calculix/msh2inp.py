#!/usr/bin/env python3
"""
Convert a Gmsh .msh2 file (27-node quadratic hexahedra, C3D27 topology)
to a CalculiX input deck (.inp) with C3D20R elements.

Gmsh 27-node hex ordering (positions 1-27 within each element):
  1-8  : corners         (bottom face 1-4 CCW, top face 5-8)
  9-12 : bottom face edge midpoints (edges 1-2, 2-3, 3-4, 4-1)
  13-16: top face edge midpoints    (edges 5-6, 6-7, 7-8, 8-5)
  17-20: vertical edge midpoints    (edges 1-5, 2-6, 3-7, 4-8)
  21   : body center
  22   : bottom face center
  23   : top face center
  24-27: side face centers

CalculiX C3D20 ordering (20 nodes):
  1-8  : corners
  9-12 : bottom face edge midpoints
  13-16: top face edge midpoints
  17-20: vertical edge midpoints

Conversion: reorder Gmsh's edge nodes to CalculiX's C3D20 order and drop
positions 21-27.

Units: N-mm-MPa.  E = 210000 MPa, nu = 0.3.
Nominal stress: 100 MPa.  Section area A = 50 mm x 10 mm = 500 mm^2.
Total load F = sigma * A = 50000 N.
Prescribed displacement ux = sigma * L / E = 100 * 200 / 210000 = 0.095238 mm.

Usage:
  python msh2inp.py <mesh.msh> <output.inp> [--load-mpa 100]
"""

import sys
import os
import argparse


def parse_msh2(msh_path):
    """Parse a Gmsh .msh2 (format 2.2) ASCII file.
    Returns nodes dict {tag: (x,y,z)} and list of (elem_tag, [node_ids]) for 27-node hexes.
    """
    nodes = {}
    elements = []
    in_nodes = False
    in_elems = False

    with open(msh_path, "r") as f:
        for line in f:
            s = line.strip()
            if s == "$Nodes":
                in_nodes = True
                in_elems = False
                continue
            if s == "$EndNodes":
                in_nodes = False
                continue
            if s == "$Elements":
                in_elems = True
                in_nodes = False
                continue
            if s == "$EndElements":
                break

            if in_nodes:
                parts = s.split()
                if len(parts) >= 4:
                    tag = int(parts[0])
                    x, y, z = float(parts[1]), float(parts[2]), float(parts[3])
                    nodes[tag] = (x, y, z)

            if in_elems:
                parts = s.split()
                if len(parts) >= 2 and parts[1].isdigit():
                    elem_tag = int(parts[0])
                    elem_type = int(parts[1])
                    n_tags = int(parts[2])
                    tags = [int(x) for x in parts[3:3 + n_tags]]
                    node_ids = [int(x) for x in parts[3 + n_tags:]]
                    # Gmsh type 12 = 27-node quadratic hexahedron (C3D27)
                    if elem_type == 12 and len(node_ids) == 27:
                        elements.append((elem_tag, node_ids))

    return nodes, elements


def gmsh27_to_calculix_c3d20(gmsh_node_ids, nodes):
    """Convert Gmsh 27-node hex connectivity to CalculiX C3D20 ordering.
    Matches Gmsh edge nodes to corner pairs and drops face/body centers.
    """
    if len(gmsh_node_ids) != 27:
        raise ValueError("Gmsh quadratic hexahedron must contain 27 nodes")
    corners = gmsh_node_ids[:8]
    remaining_edges = set(gmsh_node_ids[8:20])
    expected_edges = (
        (0, 1), (1, 2), (2, 3), (3, 0),
        (4, 5), (5, 6), (6, 7), (7, 4),
        (0, 4), (1, 5), (2, 6), (3, 7),
    )
    scale = max(1.0, *(abs(value) for tag in corners for value in nodes[tag]))
    tolerance_squared = (scale * 1e-8) ** 2
    ordered_edges = []

    for first, second in expected_edges:
        start = nodes[corners[first]]
        end = nodes[corners[second]]
        midpoint = tuple((start[axis] + end[axis]) / 2.0 for axis in range(3))
        closest = min(
            remaining_edges,
            key=lambda tag: sum(
                (nodes[tag][axis] - midpoint[axis]) ** 2 for axis in range(3)
            ),
        )
        distance_squared = sum(
            (nodes[closest][axis] - midpoint[axis]) ** 2 for axis in range(3)
        )
        if distance_squared > tolerance_squared:
            raise ValueError("Could not match a Gmsh edge node to its corner pair")
        ordered_edges.append(closest)
        remaining_edges.remove(closest)

    return [*corners, *ordered_edges]


def write_inp(nodes, elements, inp_path, fixed_tags, loaded_tags, load_ux,
              E=210000.0, nu=0.3):
    """Write a CalculiX .inp file with C3D20R elements."""
    used_node_tags = {tag for _, conn in elements for tag in conn}
    with open(inp_path, "w") as f:
        f.write("*HEADING\n")
        f.write("HSA-UQ welded plate - C3D20R from Gmsh mesh\n")
        f.write("*NODE\n")
        for tag in sorted(used_node_tags):
            x, y, z = nodes[tag]
            f.write(f"{tag}, {x:.10f}, {y:.10f}, {z:.10f}\n")

        f.write("*ELEMENT, TYPE=C3D20R, ELSET=Eall\n")
        for i, (etag, conn) in enumerate(elements):
            all_vals = [etag] + conn
            for j in range(0, len(all_vals), 16):
                chunk = all_vals[j:j + 16]
                f.write(", ".join(str(c) for c in chunk) + "\n")

        f.write("*ELSET, ELSET=Eall\n")
        for i in range(0, len(elements), 16):
            chunk = [str(elements[i + k][0]) for k in range(min(16, len(elements) - i))]
            f.write(", ".join(chunk) + "\n")

        f.write("*MATERIAL, NAME=steel\n")
        f.write("*ELASTIC\n")
        f.write(f"{E}, {nu}\n")
        f.write("*SOLID SECTION, ELSET=Eall, MATERIAL=steel\n")

        f.write("*BOUNDARY\n")
        for node_tag in fixed_tags:
            f.write(f"{node_tag}, 1, 3, 0.0\n")
        for node_tag in loaded_tags:
            f.write(f"{node_tag}, 1, 1, {load_ux:.10f}\n")

        f.write("*STEP\n")
        f.write("*STATIC\n")
        f.write("*NODE FILE\n")
        f.write("U\n")
        f.write("*EL FILE\n")
        f.write("S\n")
        f.write("*EL PRINT, ELSET=Eall\n")
        f.write("S\n")
        f.write("*END STEP\n")

    return len(elements)


def identify_bc_nodes(nodes, elements):
    """Identify fixed face (x=0) and loaded face (x=max) nodes by coordinates."""
    used_node_tags = {
        tag for _, conn in elements for tag in gmsh27_to_calculix_c3d20(conn, nodes)
    }
    used_nodes = {tag: nodes[tag] for tag in used_node_tags}
    xs = [p[0] for p in used_nodes.values()]
    x_min, x_max = min(xs), max(xs)
    fixed_tags = sorted([tag for tag, (x, y, z) in used_nodes.items()
                         if abs(x - x_min) < 1e-9])
    loaded_tags = sorted([tag for tag, (x, y, z) in used_nodes.items()
                          if abs(x - x_max) < 1e-9])
    return fixed_tags, loaded_tags, x_min, x_max


def main():
    ap = argparse.ArgumentParser(description="Convert Gmsh .msh2 to CalculiX .inp (C3D20R)")
    ap.add_argument("msh", help="Input Gmsh .msh2 file")
    ap.add_argument("inp", help="Output CalculiX .inp file")
    ap.add_argument("--load-mpa", type=float, default=100.0,
                    help="Nominal stress amplitude in MPa (default: 100)")
    ap.add_argument("--L", type=float, default=200.0, help="Plate length (mm)")
    ap.add_argument("--T", type=float, default=10.0, help="Plate thickness (mm)")
    ap.add_argument("--H", type=float, default=50.0, help="Plate height (mm)")
    ap.add_argument("--E", type=float, default=210000.0, help="Young's modulus (MPa)")
    args = ap.parse_args()

    nodes, elements = parse_msh2(args.msh)
    print(f"Parsed {len(nodes)} nodes, {len(elements)} C3D27 elements")

    c3d20_elements = []
    for elem_tag, node_ids in elements:
        if len(node_ids) == 27:
            conn = gmsh27_to_calculix_c3d20(node_ids, nodes)
            c3d20_elements.append((elem_tag, conn))

    print(f"Converted {len(c3d20_elements)} elements to C3D20R")

    fixed_tags, loaded_tags, x_min, x_max = identify_bc_nodes(nodes, elements)
    print(f"Fixed face (x={x_min:.1f}): {len(fixed_tags)} nodes")
    print(f"Loaded face (x={x_max:.1f}): {len(loaded_tags)} nodes")

    A = args.H * args.T
    sigma = args.load_mpa
    F = sigma * A
    load_ux = sigma * args.L / args.E
    print(f"Section area A = {A:.1f} mm^2")
    print(f"Nominal stress = {sigma} MPa")
    print(f"Total load F = {F:.1f} N")
    print(f"Prescribed ux = {load_ux:.6f} mm")

    ne = write_inp(nodes, c3d20_elements, args.inp, fixed_tags, loaded_tags,
                   load_ux, E=args.E, nu=0.3)
    print(f"Wrote {ne} C3D20R elements to {args.inp}")


if __name__ == "__main__":
    main()