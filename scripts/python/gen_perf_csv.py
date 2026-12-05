import csv, math, random, os
random.seed(42)
n = 1_000_000
dt = 0.05
path = "datasets/perf/perf_1m_stress_history.csv"
os.makedirs("datasets/perf", exist_ok=True)
with open(path, "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["time_s","sigma_0p4t_mpa","sigma_0p9t_mpa","sigma_1p0t_mpa","sigma_1p4t_mpa"])
    t = 0.0
    for i in range(n):
        s04 = 50.0 + 30.0*math.sin(2*math.pi*0.7*t) + 15.0*math.sin(2*math.pi*3.3*t) + 5.0*random.gauss(0,1)
        s09 = s04 + 8.0 + 6.0*math.sin(2*math.pi*1.1*t)
        s10 = s09 + 5.0
        s14 = s10 + 12.0 + 4.0*math.sin(2*math.pi*2.0*t)
        w.writerow([f"{t:.6f}", f"{s04:.6f}", f"{s09:.6f}", f"{s10:.6f}", f"{s14:.6f}"])
        t += dt
print("wrote", path, "samples:", n)
