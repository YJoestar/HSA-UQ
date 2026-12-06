#!/usr/bin/env python3
"""
HSA-UQ FEA Stress Extraction: Parse CalculiX .frd element stresses and
.inp connectivity, compute element centroids, extract Sxx at IIW reference
points, generate stress_history.csv and fea_config.json for AssessmentService.

Method:
  - Parse element STRESS from FRD (-4 STRESS section)
  - Parse element connectivity from .inp (*ELEMENT, TYPE=C3D20R)
  - Parse node coordinates from .inp (*NODE)
  - Compute element centroids from node coordinates
  - For each reference point, find nearest element centroid
  - Extract Sxx from that element's stress tensor

Usage:
  python extract_stress.py <workdir> [frd_basename] [inp_basename]
"""

import bisect
import hashlib
import json
import os
import re
import sys

PLATE_L = 200.0
PLATE_H = 50.0
PLATE_T = 10.0
WELD_TOE = 30.0
WELD_LEG = 8.0
E_MOD = 210000.0
NU = 0.3
NOMINAL_STRESS_MPA = 100.0

REFERENCE_RATIOS = (0.4, 0.9, 1.0, 1.4)


def parse_frd_stress(frd_path):
    """Parse element stresses from FRD STRESS section.

    The FRD stores all 6 stress components together per element:
      -5  SXX ...     (component header, ignored)
      ...
      -1 <elem> <Sxx> <Syy> <Szz> <Sxy> <Syz> <Szx>   (data lines)
    Negative values run together without spaces (fixed-width CalculiX format).
    Returns: dict element_number -> [Sxx, Syy, Szz, Sxy, Syz, Szx]
    """
    stresses = {}
    with open(frd_path, 'r') as f:
        lines = f.readlines()

    in_data = False
    for line in lines:
        stripped = line.strip()
        if not stripped:
            continue

        # Detect start of the combined stress data block
        if '-1' in stripped and any(c in stripped for c in ('SXX', 'SYY', 'SZZ', 'E+', 'E-')):
            # Could be data line or header; check for -1 prefix with numbers
            pass

        if stripped.startswith('-5  SXX') or stripped.startswith('-5  SYY'):
            in_data = True
            continue

        if in_data:
            if stripped == '-3':
                break
            if stripped.startswith('-1'):
                rest = stripped[3:]  # skip '-1 '
                # Extract element number: leading digits after whitespace
                m = re.match(r'\s*(\d+)', rest)
                if not m:
                    continue
                elem_num = int(m.group(1))
                # Extract all 6 stress values in scientific notation
                vals = re.findall(r'-?\d+\.\d+[Ee][-+]?\d+', rest)
                if len(vals) >= 6:
                    stresses[elem_num] = [float(v) for v in vals[:6]]

    return stresses


def parse_inp_nodes_and_elements(inp_path):
    """Parse node coordinates and element connectivity from CalculiX .inp.

    Returns: (nodes dict tag->(x,y,z), elements dict tag->[node_ids])
    """
    nodes = {}
    elements = {}
    in_nodes = False
    in_elements = False

    with open(inp_path, 'r') as f:
        for line in f:
            stripped = line.strip()
            if not stripped:
                continue
            upper = stripped.upper()

            if upper.startswith('*NODE'):
                in_nodes = True
                in_elements = False
                continue
            if upper.startswith('*ELEMENT'):
                in_nodes = False
                in_elements = True
                continue
            if upper.startswith('*'):
                in_nodes = False
                in_elements = False
                continue

            if in_nodes:
                parts = [p.strip() for p in stripped.split(',')]
                if len(parts) >= 4:
                    try:
                        tag = int(parts[0])
                        x, y, z = float(parts[1]), float(parts[2]), float(parts[3])
                        nodes[tag] = (x, y, z)
                    except ValueError:
                        pass

            if in_elements:
                parts = [p.strip() for p in stripped.split(',') if p.strip()]
                if len(parts) >= 5:
                    try:
                        elem_num = int(parts[0])
                        node_ids = [int(p) for p in parts[1:]]
                        elements[elem_num] = node_ids
                    except ValueError:
                        pass

    return nodes, elements


def compute_centroids(elements, nodes):
    """Compute element centroids from node coordinates."""
    centroids = {}
    for elem_num, node_ids in elements.items():
        xs = [nodes[n][0] for n in node_ids if n in nodes]
        ys = [nodes[n][1] for n in node_ids if n in nodes]
        zs = [nodes[n][2] for n in node_ids if n in nodes]
        if len(xs) == len(node_ids):
            cx = sum(xs) / len(xs)
            cy = sum(ys) / len(ys)
            cz = sum(zs) / len(zs)
            centroids[elem_num] = (cx, cy, cz)
    return centroids


def find_nearest_element(centroids, target_x, target_y, target_z):
    """Find the element whose centroid is closest to the target point."""
    best_elem = None
    best_dist = float('inf')
    for elem_num, (cx, cy, cz) in centroids.items():
        dist = ((cx - target_x) ** 2 + (cy - target_y) ** 2 + (cz - target_z) ** 2) ** 0.5
        if dist < best_dist:
            best_dist = dist
            best_elem = elem_num
    return best_elem, best_dist


def extract_reference_stresses(stresses, centroids):
    """Extract Sxx at the 4 IIW reference points."""
    results = {}
    for i, ratio in enumerate(REFERENCE_RATIOS, start=1):
        target_x = WELD_TOE + ratio * PLATE_T
        target_y = PLATE_H
        target_z = PLATE_T / 2

        elem_num, dist = find_nearest_element(centroids, target_x, target_y, target_z)

        if elem_num is not None and elem_num in stresses:
            sxx = stresses[elem_num][0]
            results[f'r{i}'] = {
                'ratio': ratio,
                'x': target_x,
                'y': target_y,
                'z': target_z,
                'element': elem_num,
                'centroid_distance_mm': dist,
                'sigma_xx': sxx,
                'sigma_n': abs(sxx),
                'von_mises': abs(sxx),
            }
        else:
            results[f'r{i}'] = None

    return results


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(8192), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    if len(sys.argv) < 2:
        print("Usage: python extract_stress.py <workdir> [frd_basename] [inp_basename]")
        sys.exit(1)

    workdir = sys.argv[1]
    frd_base = sys.argv[2] if len(sys.argv) > 2 else "model"
    inp_base = sys.argv[3] if len(sys.argv) > 3 else "model"

    frd_path = os.path.join(workdir, f"{frd_base}.frd")
    inp_path = os.path.join(workdir, f"{inp_base}.inp")

    if not os.path.exists(frd_path):
        print(f"FRD file not found: {frd_path}")
        sys.exit(1)
    if not os.path.exists(inp_path):
        print(f"INP file not found: {inp_path}")
        sys.exit(1)

    run_name = os.path.basename(os.path.normpath(workdir)).lower()
    representation = "nofillet" if "nofillet" in run_name.split("_") else "fillet"

    # Determine mesh size from run name
    mesh_size = "coarse"
    if "medium" in run_name:
        mesh_size = "medium"
    elif "refined" in run_name:
        mesh_size = "refined"

    print(f"Parsing FRD: {frd_path}")
    stresses = parse_frd_stress(frd_path)
    print(f"  Element stresses: {len(stresses)}")

    print(f"Parsing INP: {inp_path}")
    nodes, elements = parse_inp_nodes_and_elements(inp_path)
    print(f"  Nodes: {len(nodes)}, Elements: {len(elements)}")

    centroids = compute_centroids(elements, nodes)
    print(f"  Centroids: {len(centroids)}")

    ref_results = extract_reference_stresses(stresses, centroids)

    print("\nReference point stresses (Sxx from nearest element centroid):")
    for key, r in sorted(ref_results.items()):
        if r:
            print(f"  {key}: x={r['x']:.1f}, elem={r['element']}, "
                  f"dist={r['centroid_distance_mm']:.2f}mm, "
                  f"sigma_xx={r['sigma_xx']:.2f} MPa")
        else:
            print(f"  {key}: NOT FOUND")

    # Write stress_history.csv
    csv_path = os.path.join(workdir, "stress_history.csv")
    with open(csv_path, 'w') as f:
        f.write("# HSA-UQ FEA-derived stress history\n")
        f.write("# Reference points: x = weld_toe + {0.4, 0.9, 1.0, 1.4} * t\n")
        f.write("# weld_toe=30mm, t=10mm, y=H=50mm, z=t/2=5mm\n")
        f.write("# Source: CalculiX C3D20R FEA (ccx_i8 2.23)\n")
        f.write("# Stress component: Sxx from element stress output\n")
        f.write("# stress_component, x_mm, y_mm, z_mm, sigma_MPa\n")
        for key, r in sorted(ref_results.items()):
            if r:
                f.write(f"Sxx, {r['x']:.1f}, {r['y']:.1f}, {r['z']:.1f}, {r['sigma_n']:.6f}\n")
    print(f"\nCSV written: {csv_path}")

    # Write fea_config.json
    config = {
        "solver": "CalculiX ccx_i8",
        "solver_version": "2.23",
        "geometry": {
            "plate_L_mm": PLATE_L,
            "plate_H_mm": PLATE_H,
            "plate_T_mm": PLATE_T,
            "weld_toe_mm": WELD_TOE,
            "weld_leg_mm": WELD_LEG,
            "representation": representation,
        },
        "mesh": {
            "size": mesh_size,
            "element_type": "C3D20R",
            "element_order": "quadratic",
            "integration": "reduced",
        },
        "material": {
            "E_MPa": E_MOD,
            "nu": NU,
        },
        "loading": {
            "type": "static_linear_elastic",
            "nominal_stress_MPa": NOMINAL_STRESS_MPA,
            "load_method": "prescribed_displacement",
            "ux_mm": NOMINAL_STRESS_MPA * PLATE_L / E_MOD,
        },
        "boundary_conditions": {
            "x=0": "encastre (ux=uy=uz=0)",
            "x=L": "prescribed ux",
        },
        "stress_recovery": {
            "method": "element_stress_nearest_centroid",
            "source": "CalculiX element stresses (FRD STRESS section)",
            "formula": "Sxx = sigma[0] from nearest element centroid to reference point",
        },
        "coordinate_system": {
            "description": "Local weld-toe frame",
            "tangent": "+z (weld toe line direction)",
            "surface_normal": "-y (out of plate top surface)",
            "in_plate_normal": "+x (normal to weld toe in plate plane)",
            "sigma_n_formula": "n^T * sigma * n where n = (1,0,0) = Sxx",
        },
        "reference_points": {
            k: {
                "ratio": r['ratio'],
                "x_mm": r['x'],
                "y_mm": r['y'],
                "z_mm": r['z'],
                "element": r['element'],
                "centroid_distance_mm": r['centroid_distance_mm'],
                "sigma_xx_MPa": r['sigma_xx'],
                "sigma_n_MPa": r['sigma_n'],
                "von_mises_MPa": r['von_mises'],
            }
            for k, r in sorted(ref_results.items()) if r
        },
        "provenance": {
            "solver_input": inp_path,
            "solver_output_frd": frd_path,
            "solver_output_sha256": sha256_file(frd_path) if os.path.exists(frd_path) else None,
            "input_sha256": sha256_file(inp_path) if os.path.exists(inp_path) else None,
            "csv_file": csv_path,
        },
        "units": "N-mm-MPa",
    }

    config_path = os.path.join(workdir, "fea_config.json")
    with open(config_path, 'w') as f:
        json.dump(config, f, indent=2)
    print(f"JSON config written: {config_path}")
    print("\nStress extraction complete!")


if __name__ == "__main__":
    main()
