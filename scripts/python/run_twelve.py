#!/usr/bin/env python3
"""
Set up and run the remaining twelve-run experiment (runs 03-12).
Generates .inp files using gen_inp.py, runs ccx, and creates run_meta.json.
"""
import json
import os
import subprocess
import sys
import hashlib

BASE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "fea", "experiments", "twelve_run")
CCX = "ccx_i8"
GEN_INP = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "fea", "calculix", "gen_inp.py")

RUN_DEFS = [
    {"number": 3,  "mesh": "medium",   "fillet": True,  "method": "linear",  "distance": "nominal"},
    {"number": 4,  "mesh": "medium",   "fillet": False, "method": "linear",  "distance": "nominal"},
    {"number": 5,  "mesh": "refined",  "fillet": True,  "method": "linear",  "distance": "nominal"},
    {"number": 6,  "mesh": "refined",  "fillet": False, "method": "linear",  "distance": "nominal"},
    {"number": 7,  "mesh": "medium",   "fillet": True,  "method": "quadratic", "distance": "nominal"},
    {"number": 8,  "mesh": "medium",   "fillet": False, "method": "quadratic", "distance": "nominal"},
    {"number": 9,  "mesh": "medium",   "fillet": True,  "method": "linear",  "distance": "lower"},
    {"number": 10, "mesh": "medium",   "fillet": True,  "method": "linear",  "distance": "upper"},
    {"number": 11, "mesh": "medium",   "fillet": True,  "method": "quadratic", "distance": "lower"},
    {"number": 12, "mesh": "medium",   "fillet": True,  "method": "quadratic", "distance": "upper"},
]

MESH_SIZES = {"coarse": 2.0, "medium": 1.0, "refined": 0.5}


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(8192), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    
    for rd in RUN_DEFS:
        num = rd["number"]
        dname = f"run_{num:02d}"
        run_dir = os.path.join(BASE, dname)
        os.makedirs(run_dir, exist_ok=True)
        
        mesh_size = MESH_SIZES[rd["mesh"]]
        tag = "fillet" if rd["fillet"] else "nofillet"
        inp_name = f"plate_{tag}_{mesh_size}.inp"
        inp_path = os.path.join(run_dir, inp_name)
        
        # Generate .inp if it doesn't exist
        if not os.path.exists(inp_path):
            cmd = [
                sys.executable, GEN_INP,
                "--mesh", rd["mesh"],
                "--out", run_dir,
            ]
            if rd["fillet"]:
                cmd.append("--fillet")
            else:
                cmd.append("--no-fillet")
            
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
            if result.returncode != 0:
                print(f"  ERROR generating {inp_name}: {result.stderr}")
                continue
            print(f"  {result.stdout.strip()}")
        
        # Run ccx
        job_name = os.path.splitext(inp_name)[0]
        print(f"Running ccx for run {num} ({job_name})...")
        result = subprocess.run(
            [CCX, "-i", job_name],
            capture_output=True, text=True, timeout=600,
            cwd=run_dir,
        )
        
        # Check outputs
        frd_path = os.path.join(run_dir, f"{job_name}.frd")
        sta_path = os.path.join(run_dir, f"{job_name}.sta")
        frd_exists = os.path.exists(frd_path)
        frd_size = os.path.getsize(frd_path) if frd_exists else 0
        
        exit_code = result.returncode
        status = "completed" if frd_exists and exit_code == 0 else "failed"
        
        # Create run_meta.json
        meta = {
            "run": num,
            "mesh": rd["mesh"],
            "fillet": rd["fillet"],
            "method": rd["method"],
            "distance": rd["distance"],
            "ccx_exit": exit_code,
            "frd_exists": frd_exists,
            "frd_size": frd_size,
            "hashes": {},
            "ccx_stdout": result.stdout[-2000:] if result.stdout else "",
            "ccx_stderr": result.stderr[-2000:] if result.stderr else "",
        }
        
        if os.path.exists(inp_path):
            meta["hashes"][inp_name] = sha256_file(inp_path)
        if frd_exists:
            meta["hashes"][f"{job_name}.frd"] = sha256_file(frd_path)
        
        meta_path = os.path.join(run_dir, "run_meta.json")
        with open(meta_path, "w") as f:
            json.dump(meta, f, indent=2)
        
        print(f"  Run {num}: exit={exit_code}, frd={frd_exists} ({frd_size} bytes), status={status}")
        print(f"  Meta written to {meta_path}")


if __name__ == "__main__":
    main()
