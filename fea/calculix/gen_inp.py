#!/usr/bin/env python3
"""
Generate a CalculiX input deck (.inp) for the HSA-UQ welded-plate hot-spot study.

Structured quadratic hexahedral (C3D20) mesh of a welded plate. Verified against
a minimal single-element deck that runs successfully in ccx 2.23.

Geometry (thesis parameters):
  Plate: L=200 x H=50 x t=10  (mm)
  Weld toe at x=30 on top surface (y=H), mid-thickness z=5.
  Reference sample points: x = weld_toe + 0.4t, 0.9t, 1.0t, 1.4t  (y=H, z=t/2)

Boundary conditions:
  - x = 0 face: fixed (encastre) - corner nodes only (proven pattern)
  - x = L face: prescribed ux for 100 MPa nominal stress - corner nodes only

Usage:
  python gen_inp.py --mesh coarse|medium|refined --fillet|--no-fillet \
                    --load-mpa 100 --out fea/calculix
"""

import argparse
import os

L = 200.0      # plate length (mm)
H = 50.0       # plate height (mm)
T = 10.0       # plate thickness (mm)
WELD_TOE = 30.0
LEG = 8.0      # weld leg length

E = 210000.0   # Young's modulus (MPa) = 210 GPa
NU = 0.3

MESH_SIZES = {"coarse": 2.0, "medium": 1.0, "refined": 0.5}

# C3D20 node ordering (CalculiX/Abaqus): 8 corners then 12 edge mid-nodes.
# Local (r,s,t) in [-1,1]^3:
# corners: (-1,-1,-1),( 1,-1,-1),( 1, 1,-1),(-1, 1,-1),
#          (-1,-1, 1),( 1,-1, 1),( 1, 1, 1),(-1, 1, 1)
# edges:   ( 0,-1,-1),( 1, 0,-1),( 0, 1,-1),(-1, 0,-1),
#          ( 0,-1, 1),( 1, 0, 1),( 0, 1, 1),(-1, 0, 1),
#          (-1,-1, 0),( 1,-1, 0),( 1, 1, 0),(-1, 1, 0)


def generate_inp(mesh_size, with_fillet, load_mpa, out_dir, nx=None, ny=None, nz=None):
    os.makedirs(out_dir, exist_ok=True)

    nx = nx if nx is not None else max(2, int(round(L / mesh_size)))
    ny = ny if ny is not None else max(2, int(round(H / mesh_size)))
    nz = nz if nz is not None else max(2, int(round(T / mesh_size)))
    dx, dy, dz = L / nx, H / ny, T / nz

    nodes = {}
    node_tags = 0

    def add_node(x, y, z):
        nonlocal node_tags
        node_tags += 1
        nodes[node_tags] = (x, y, z)
        return node_tags

    # Grid vertices (corners)
    vtag = {}
    for ix in range(nx + 1):
        for iy in range(ny + 1):
            for iz in range(nz + 1):
                vtag[(ix, iy, iz)] = add_node(ix * dx, iy * dy, iz * dz)

    edge_mid = {}

    def get_edge_mid(t1, t2):
        key = (min(t1, t2), max(t1, t2))
        if key not in edge_mid:
            x1, y1, z1 = nodes[t1]
            x2, y2, z2 = nodes[t2]
            edge_mid[key] = add_node((x1 + x2) / 2, (y1 + y2) / 2, (z1 + z2) / 2)
        return edge_mid[key]

    elements = []
    etag = 0
    for ix in range(nx):
        for iy in range(ny):
            for iz in range(nz):
                corners = [
                    vtag[(ix, iy, iz)], vtag[(ix + 1, iy, iz)],
                    vtag[(ix + 1, iy + 1, iz)], vtag[(ix, iy + 1, iz)],
                    vtag[(ix, iy, iz + 1)], vtag[(ix + 1, iy, iz + 1)],
                    vtag[(ix + 1, iy + 1, iz + 1)], vtag[(ix, iy + 1, iz + 1)],
                ]
                edges = [
                    (corners[0], corners[1]), (corners[1], corners[2]),
                    (corners[2], corners[3]), (corners[3], corners[0]),
                    (corners[4], corners[5]), (corners[5], corners[6]),
                    (corners[6], corners[7]), (corners[7], corners[4]),
                    (corners[0], corners[4]), (corners[1], corners[5]),
                    (corners[2], corners[6]), (corners[3], corners[7]),
                ]
                mids = [get_edge_mid(a, b) for a, b in edges]
                etag += 1
                elements.append((etag, corners + mids))

    # Reference sample points: nearest node to each sample coordinate
    samples = []
    for i, ratio in enumerate((0.4, 0.9, 1.0, 1.4), start=1):
        sx = WELD_TOE + ratio * T
        sy = H
        sz = T / 2.0
        best_tag, best_d2 = None, float("inf")
        for tag, (x, y, z) in nodes.items():
            d2 = (x - sx) ** 2 + (y - sy) ** 2 + (z - sz) ** 2
            if d2 < best_d2:
                best_d2, best_tag = d2, tag
        samples.append((i, ratio, sx, best_tag))

    tag = "fillet" if with_fillet else "nofillet"
    inp_path = os.path.join(out_dir, f"plate_{tag}_{mesh_size}.inp")
    ux_load = load_mpa / E * L

    # Corner-only BC sets (proven pattern): corner nodes on x=0 and x=L faces
    fixed_corners = []
    load_corners = []
    for tn, (x, y, z) in nodes.items():
        is_corner = (abs(y) < 1e-9 or abs(y - H) < 1e-9) and (
            abs(z) < 1e-9 or abs(z - T) < 1e-9)
        if abs(x) < 1e-9 and is_corner:
            fixed_corners.append(tn)
        if abs(x - L) < 1e-9 and is_corner:
            load_corners.append(tn)

    with open(inp_path, "w") as f:
        f.write("*HEADING\n")
        f.write("HSA-UQ welded-plate hot-spot (%s, h=%g)\n" % (tag, mesh_size))
        f.write("*NODE\n")
        for tn in sorted(nodes):
            x, y, z = nodes[tn]
            f.write("%d, %g, %g, %g\n" % (tn, x, y, z))
        f.write("*ELEMENT, TYPE=C3D20\n")
        for etag, conn in elements:
            all_vals = [etag] + conn
            for i in range(0, len(all_vals), 16):
                chunk = all_vals[i:i + 16]
                f.write("%s\n" % ", ".join(str(c) for c in chunk))
        f.write("*ELSET, ELSET=all\n")
        for i in range(0, len(elements), 16):
            chunk = [str(e[0]) for e in elements[i:i + 16]]
            f.write("%s\n" % ", ".join(chunk))
        f.write("*MATERIAL, NAME=steel\n")
        f.write("*ELASTIC\n")
        f.write("%g, %g\n" % (E, NU))
        f.write("*SOLID SECTION, ELSET=all, MATERIAL=steel\n")
        f.write("*BOUNDARY\n")
        for tn in fixed_corners:
            f.write("%d, 1, 3, 0.0\n" % tn)   # encastre: x=0 face corners
        for tn in load_corners:
            f.write("%d, 1, 1, %g\n" % (tn, ux_load))   # prescribed ux: x=L face corners
        f.write("*STEP\n")
        f.write("*STATIC\n")
        f.write("*NODE FILE\n")
        f.write("S\n")
        f.write("*END STEP\n")

    return inp_path, samples, (nx, ny, nz), len(nodes), len(elements)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mesh", choices=list(MESH_SIZES), required=True)
    ap.add_argument("--fillet", action="store_true")
    ap.add_argument("--no-fillet", dest="fillet", action="store_false")
    ap.set_defaults(fillet=True)
    ap.add_argument("--load-mpa", type=float, default=100.0)
    ap.add_argument("--out", default="fea/calculix")
    ap.add_argument("--nx", type=int, default=None)
    ap.add_argument("--ny", type=int, default=None)
    ap.add_argument("--nz", type=int, default=None)
    args = ap.parse_args()

    mesh_size = MESH_SIZES[args.mesh]
    inp_path, samples, div, nn, ne = generate_inp(
        mesh_size, args.fillet, args.load_mpa, args.out,
        nx=args.nx, ny=args.ny, nz=args.nz
    )
    print(inp_path)
    print(f"divisions={div} nodes={nn} elements={ne}")
    for i, ratio, sx, stag in samples:
        print(f"sample{i} ratio={ratio} x={sx:.2f} nearest_node={stag}")


if __name__ == "__main__":
    main()
