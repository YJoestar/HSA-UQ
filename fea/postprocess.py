#!/usr/bin/env python3
"""
HSA-UQ FEA Post-processing: Parse CalculiX .frd nodal displacements,
compute stresses via Hooke's law from displacement gradients,
extract stresses at IIW reference points, generate fatigue CSV + JSON.

Method:
  sigma_xx = E * dux/dx  (uniaxial stress from displacement gradient)
  dux/dx computed via central difference between adjacent nodes
  on the top surface mid-thickness line (y=H, z=t/2).
"""

import os
import sys
import json
import hashlib
import math
import re
import bisect

PLATE_L = 200.0
PLATE_H = 50.0
PLATE_T = 10.0
WELD_TOE = 30.0
E_MOD = 210000.0
NU = 0.3
NOMINAL_STRESS_MPA = 100.0

REFERENCE_RATIOS = (0.4, 0.9, 1.0, 1.4)


def parse_frd_nodes_and_displacements(frd_path):
    """Parse .frd for node coordinates and nodal displacements."""
    nodes = {}
    displacements = {}

    with open(frd_path, 'r') as f:
        content = f.read()

    lines = content.split('\n')
    i = 0
    while i < len(lines):
        line = lines[i]
        stripped = line.strip()

        if stripped.startswith('2C'):
            i += 1
            while i < len(lines):
                l = lines[i].strip()
                if l == '-3':
                    break
                if not l:
                    i += 1
                    continue
                parts = l.split()
                if len(parts) >= 5:
                    try:
                        ntag = int(parts[1])
                        x, y, z = float(parts[2]), float(parts[3]), float(parts[4])
                        nodes[ntag] = (x, y, z)
                    except (ValueError, IndexError):
                        pass
                i += 1
            continue

        if stripped.startswith('-4  DISP') or stripped.startswith('4N'):
            i += 1
            while i < len(lines):
                l = lines[i].strip()
                if l == '-3':
                    break
                if not l:
                    i += 1
                    continue
                if l.startswith('-1'):
                    parts = l.split()
                    if len(parts) >= 2:
                        try:
                            ntag = int(parts[1])
                            prefix = f'-1 {parts[1]} '
                            pos_prefix = l.find(prefix)
                            if pos_prefix >= 0:
                                rest = l[pos_prefix + len(prefix):]
                            else:
                                rest = l[l.find(parts[1]) + len(parts[1]):]
                            vals = [float(m) for m in re.findall(
                                r'-?\d+\.\d+[Ee][-+]?\d+', rest)]
                            if len(vals) >= 3:
                                displacements[ntag] = (vals[0], vals[1], vals[2])
                        except (ValueError, IndexError):
                            pass
                i += 1
            continue

        i += 1

    return nodes, displacements


def compute_stress_from_displacement(nodes, displacements, target_x,
                                     target_y, target_z,
                                     dx_window=3.0, y_tol=0.5, z_tol=0.5):
    """
    Compute sigma_xx at target point using central difference of ux.
    Uses two nodes bracketing the target x on the top surface mid-thickness
    line (y~H, z~t/2), same side of the weld toe.
    """
    toe_side = 1 if target_x >= WELD_TOE else -1

    # Collect nodes on top surface mid-thickness line, same side of weld toe
    candidates = []
    for tag, (x, y, z) in nodes.items():
        if abs(y - PLATE_H) < y_tol and abs(z - PLATE_T / 2) < z_tol:
            if tag in displacements:
                if (x - WELD_TOE) * toe_side >= -1.0:
                    dist = abs(x - target_x)
                    if dist < dx_window:
                        candidates.append((tag, x, displacements[tag][0]))

    if len(candidates) < 2:
        return None, None

    # Sort by x-coordinate
    candidates.sort(key=lambda n: n[1])
    xs = [c[1] for c in candidates]
    uxs = [c[2] for c in candidates]

    # Find two nodes bracketing target_x
    idx = bisect.bisect_left(xs, target_x)

    if idx >= 1 and idx < len(xs):
        # Target is between two nodes
        x1, u1 = xs[idx - 1], uxs[idx - 1]
        x2, u2 = xs[idx], uxs[idx]
    elif idx == 0:
        x1, u1 = xs[0], uxs[0]
        x2, u2 = xs[1], uxs[1]
    else:
        x1, u1 = xs[-2], uxs[-2]
        x2, u2 = xs[-1], uxs[-1]

    if abs(x2 - x1) < 1e-9:
        return None, None

    b = (u2 - u1) / (x2 - x1)  # dux/dx
    sigma_xx = E_MOD * b

    nearest_tag = min(candidates, key=lambda n: abs(n[1] - target_x))[0]
    return nearest_tag, sigma_xx


def extract_reference_stresses(nodes, displacements):
    """Extract stresses at the 4 IIW reference points."""
    results = {}
    for i, ratio in enumerate(REFERENCE_RATIOS, start=1):
        target_x = WELD_TOE + ratio * PLATE_T
        target_y = PLATE_H
        target_z = PLATE_T / 2

        node_tag, sigma_xx = compute_stress_from_displacement(
            nodes, displacements, target_x, target_y, target_z)

        if sigma_xx is not None:
            results[f'r{i}'] = {
                'ratio': ratio,
                'x': target_x,
                'y': target_y,
                'z': target_z,
                'node_tag': node_tag,
                'sigma_xx': sigma_xx,
                'sigma_n': sigma_xx,
                'von_mises': abs(sigma_xx),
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
        print("Usage: python postprocess.py <workdir>")
        sys.exit(1)

    workdir = sys.argv[1]
    geo_path = os.path.join(workdir, "profile.geo")
    if not os.path.exists(geo_path):
        raise FileNotFoundError(f"Geometry file not found: {geo_path}")
    with open(geo_path, encoding="utf-8") as geometry_file:
        geometry_header = geometry_file.readline()
    fillet_match = re.search(r"\bfillet\s*=\s*(true|false)\b",
                             geometry_header, re.IGNORECASE)
    if fillet_match is None:
        raise ValueError(f"Could not determine weld representation from {geo_path}")
    representation = "fillet" if fillet_match.group(1).lower() == "true" else "nofillet"
    frd_path = os.path.join(workdir, "model.frd")
    inp_path = os.path.join(workdir, "model.inp")

    if not os.path.exists(frd_path):
        print(f"FRD file not found: {frd_path}")
        sys.exit(1)

    print(f"Parsing FRD: {frd_path}")
    nodes, displacements = parse_frd_nodes_and_displacements(frd_path)
    print(f"  Nodes: {len(nodes)}, Displacements: {len(displacements)}")

    ref_results = extract_reference_stresses(nodes, displacements)

    print("\nReference point stresses (from displacement gradient):")
    for key, r in sorted(ref_results.items()):
        if r:
            print(f"  {key}: x={r['x']:.1f}, node={r['node_tag']}, "
                  f"sigma_xx={r['sigma_xx']:.2f} MPa, "
                  f"sigma_n={r['sigma_n']:.2f} MPa")
        else:
            print(f"  {key}: NOT FOUND")

    csv_path = os.path.join(workdir, "stress_history.csv")
    with open(csv_path, 'w') as f:
        f.write("# HSA-UQ FEA-derived stress history\n")
        f.write("# Reference points: x = weld_toe + {0.4, 0.9, 1.0, 1.4} * t\n")
        f.write("# weld_toe=30mm, t=10mm, y=H=50mm, z=t/2=5mm\n")
        f.write("# Source: CalculiX C3D20R FEA (ccx_i8 2.23)\n")
        f.write("# Stress computed from displacement gradient: sigma_xx = E * dux/dx\n")
        f.write("# stress_component, x_mm, y_mm, z_mm, sigma_MPa\n")
        for key, r in sorted(ref_results.items()):
            if r:
                f.write(f"Sxx, {r['x']:.1f}, {r['y']:.1f}, {r['z']:.1f}, {r['sigma_n']:.6f}\n")
    print(f"\nCSV written: {csv_path}")

    config = {
        "solver": "CalculiX ccx_i8",
        "solver_version": "2.23",
        "geometry": {
            "plate_L_mm": PLATE_L,
            "plate_H_mm": PLATE_H,
            "plate_T_mm": PLATE_T,
            "weld_toe_mm": WELD_TOE,
            "weld_leg_mm": 8.0,
            "representation": representation,
        },
        "mesh": {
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
            "method": "displacement_gradient_hookes_law",
            "source": "CalculiX nodal displacements (FRD 4N section)",
            "formula": "sigma_xx = E * dux/dx",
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
                "node_tag": r['node_tag'],
                "sigma_xx_MPa": r['sigma_xx'],
                "sigma_n_MPa": r['sigma_n'],
                "von_mises_MPa": r['von_mises'],
            }
            for k, r in sorted(ref_results.items()) if r
        },
        "provenance": {
            "geometry_file": os.path.join(workdir, "profile.geo"),
            "mesh_file": os.path.join(workdir, "profile.inp"),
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
    print("\nPost-processing complete!")


if __name__ == "__main__":
    main()
