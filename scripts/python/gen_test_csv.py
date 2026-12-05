import csv, math, os

outdir = "datasets/test"
os.makedirs(outdir, exist_ok=True)

# ---- 1. Linear field: sigma = 50 + 20*(x/t) sampled at 0.4, 1.0 ----
# At reference points: 0.4t -> 58, 1.0t -> 70 (linear, exact)
# Linear extrapolation: (5/3)*58 - (2/3)*70 = 96.667 - 46.667 = 50.0
with open(os.path.join(outdir, "linear_field.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_1p0t_mpa"])
    for i in range(101):
        t = i * 0.05
        w.writerow([f"{t:.6f}", "58.000000", "70.000000"])

# ---- 2. Quadratic field: sigma = 40 + 10*(x/t) + 5*(x/t)^2 at 0.4, 0.9, 1.4 ----
# 0.4: 40+4+0.8=44.8 ; 0.9: 40+9+4.05=53.05 ; 1.4: 40+14+9.8=63.8
# Quadratic: (63/25)*44.8 - (56/25)*53.05 + (18/25)*63.8
# = 113.216 - 118.816 + 45.936 = 40.336 (approx 40, the constant term)
with open(os.path.join(outdir, "quadratic_field.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p4t_mpa"])
    for i in range(101):
        t = i * 0.05
        w.writerow([f"{t:.6f}", "44.800000", "53.050000", "63.800000"])

# ---- 3. Constant stress history ----
with open(os.path.join(outdir, "constant_stress.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p0t_mpa","sigma_1p4t_mpa"])
    for i in range(101):
        t = i * 0.05
        w.writerow([f"{t:.6f}", "45.000000", "45.000000", "45.000000", "45.000000"])

# ---- 4. Monotonic increasing history ----
with open(os.path.join(outdir, "monotonic_increasing.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p0t_mpa","sigma_1p4t_mpa"])
    for i in range(101):
        t = i * 0.05
        s = 30.0 + i * 0.5
        w.writerow([f"{t:.6f}", f"{s:.6f}", f"{s+5:.6f}", f"{s+8:.6f}", f"{s+12:.6f}"])

# ---- 5. History with plateaus / repeated reversal values ----
with open(os.path.join(outdir, "plateau_history.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p0t_mpa","sigma_1p4t_mpa"])
    values = [40, 40, 40, 60, 60, 60, 40, 40, 40, 60, 60, 60]
    for i, s in enumerate(values):
        t = i * 0.1
        w.writerow([f"{t:.6f}", f"{s:.6f}", f"{s+5:.6f}", f"{s+8:.6f}", f"{s+12:.6f}"])

# ---- 6. Negative stresses ----
with open(os.path.join(outdir, "negative_stress.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p0t_mpa","sigma_1p4t_mpa"])
    for i in range(51):
        t = i * 0.1
        s = -20.0 + 10.0 * math.sin(2 * math.pi * i / 50)
        w.writerow([f"{t:.6f}", f"{s:.6f}", f"{s+5:.6f}", f"{s+8:.6f}", f"{s+12:.6f}"])

# ---- 7. INVALID: Non-monotonic / duplicate timestamps ----
with open(os.path.join(outdir, "invalid_nonmonotonic_timestamps.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p0t_mpa","sigma_1p4t_mpa"])
    rows = [(0.0, 40), (0.5, 60), (0.3, 50), (0.5, 55), (1.0, 70)]  # 0.5 repeated, non-monotonic
    for t, s in rows:
        w.writerow([f"{t:.6f}", f"{s:.6f}", f"{s+5:.6f}", f"{s+8:.6f}", f"{s+12:.6f}"])

# ---- 8. INVALID: Missing columns ----
with open(os.path.join(outdir, "invalid_missing_columns.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_1p0t_mpa"])  # missing 0.9t and 1.4t
    for i in range(51):
        t = i * 0.05
        w.writerow([f"{t:.6f}", "50.000000", "70.000000"])

# ---- 9. INVALID: Non-numeric values ----
with open(os.path.join(outdir, "invalid_nonnumeric.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p0t_mpa","sigma_1p4t_mpa"])
    for i in range(51):
        t = i * 0.05
        if i == 25:
            w.writerow([f"{t:.6f}", "NOT_A_NUMBER", "60.000000", "65.000000", "70.000000"])
        else:
            w.writerow([f"{t:.6f}", "50.000000", "60.000000", "65.000000", "70.000000"])

# ---- 10. INVALID: NaN and infinity ----
with open(os.path.join(outdir, "invalid_nan_inf.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p0t_mpa","sigma_1p4t_mpa"])
    for i in range(51):
        t = i * 0.05
        if i == 25:
            w.writerow([f"{t:.6f}", "NaN", "60.000000", "65.000000", "70.000000"])
        elif i == 30:
            w.writerow([f"{t:.6f}", "Inf", "60.000000", "65.000000", "70.000000"])
        else:
            w.writerow([f"{t:.6f}", "50.000000", "60.000000", "65.000000", "70.000000"])

print("Wrote test datasets to", outdir)
