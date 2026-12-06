#!/usr/bin/env python3
"""Run Gmsh on all 6 .geo files to produce quadratic hexahedral meshes."""
import subprocess, os, shutil

base = "d:/HCU CQ/fea/geometry"
mesh_out = {
    ("coarse", True):     "d:/HCU CQ/fea/meshes/coarse_with_weld/plate_fillet_coarse.msh",
    ("coarse", False):    "d:/HCU CQ/fea/meshes/coarse_without_weld/plate_nofillet_coarse.msh",
    ("medium", True):     "d:/HCU CQ/fea/meshes/medium_with_weld/plate_fillet_medium.msh",
    ("medium", False):    "d:/HCU CQ/fea/meshes/medium_without_weld/plate_nofillet_medium.msh",
    ("refined", True):    "d:/HCU CQ/fea/meshes/refined_with_weld/plate_fillet_refined.msh",
    ("refined", False):   "d:/HCU CQ/fea/meshes/refined_without_weld/plate_nofillet_refined.msh",
}

for (density, fillet), out in mesh_out.items():
    tag = "fillet" if fillet else "nofillet"
    geo = os.path.join(base, f"plate_{tag}_{density}.geo")
    geo_name = f"plate_{tag}_{density}"
    out_dir = os.path.dirname(out)
    os.makedirs(out_dir, exist_ok=True)
    # Run from geometry dir so Gmsh writes -o output correctly
    tmp_msh = os.path.join(base, geo_name + ".msh")
    # Clean any previous output
    if os.path.exists(tmp_msh):
        os.remove(tmp_msh)
    r = subprocess.run(
        ["D:/msys/ucrt64/bin/gmsh.exe", geo_name + ".geo", "-3", "-o", geo_name + ".msh", "-format", "msh2"],
        capture_output=True, text=True, timeout=300, cwd=base,
    )
    # Copy the generated mesh to the target location
    if os.path.exists(tmp_msh) and os.path.getsize(tmp_msh) > 1000:
        shutil.copy2(tmp_msh, out)
        os.remove(tmp_msh)
    lines = r.stdout.splitlines()
    summary = [l for l in lines if "nodes" in l and "elements" in l]
    size = os.path.getsize(out) if os.path.exists(out) else 0
    status = "OK" if os.path.exists(out) and size > 1000 else "FAIL"
    print(f"[{status}] {density} {'weld' if fillet else 'noweld'}: RC={r.returncode} size={size}")
    for s in summary[-2:]:
        print(f"    {s}")
    for w in [l for l in lines if "Warning" in l and ("elements" in l or "volume" in l or "surface" in l)][-3:]:
        print(f"    WARN: {w}")
    if r.returncode != 0 and not os.path.exists(out):
        print(f"    STDERR: {r.stderr[-300:]}")