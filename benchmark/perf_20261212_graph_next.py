"""Run the two API benchmark binaries in alternating order and write paired timings."""
import csv
from statistics import median, quantiles
import subprocess
import sys

base, head = sys.argv[1:]
writer = csv.writer(sys.stdout, lineterminator="\n")
writer.writerow("case,n,m,batch,checksum,repeat,order,base_cpu_ns,head_cpu_ns,base_wall_ns,head_wall_ns".split(","))
runs = {}
for i in range(12):
    order = "AB" if i % 2 == 0 else "BA"
    results = {}
    for label in order:
        binary = base if label == "A" else head
        rows = csv.reader(subprocess.check_output([binary], text=True).splitlines())
        results[label] = {tuple(key): (int(cpu), int(wall)) for *key, cpu, wall in rows}
    a, b = results["A"], results["B"]
    if not a or a.keys() != b.keys() or (i and runs.keys() != a.keys()):
        raise ValueError("different inputs or checksums")
    for key, (x, u) in a.items():
        y, v = b[key]
        if min(x, y, u, v) <= 0:
            raise ValueError(f"timer resolution for {key}")
        runs.setdefault(key, []).append((x, y))
        writer.writerow([*key, i, order, x, y, u, v])
for key, samples in runs.items():
    times = [median(series) / int(key[3]) / 1e6 for series in zip(*samples)]
    q1, mid, q3 = quantiles([100 * (y / x - 1) for x, y in samples], n=4, method="inclusive")
    print(f"{key[0]:22s} {times[0]:9.5f} -> {times[1]:9.5f} ms  {mid:+6.1f}% [{q1:+5.1f}, {q3:+5.1f}]", file=sys.stderr)
