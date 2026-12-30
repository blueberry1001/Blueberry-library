"""Run from the repository root with paths to the base and candidate executables."""
import csv
import statistics
import subprocess
import sys

base, head = sys.argv[1:]
runs = {}
for i in range(11):
    for exe in ([base, head] if i % 2 == 0 else [head, base]):
        lines = subprocess.check_output([exe], text=True).splitlines()
        if not lines:
            raise ValueError(f"no measurements from {exe}")
        for *key, cpu, wall in csv.reader(lines):
            if min(int(cpu), int(wall)) <= 0:
                raise ValueError(f"invalid timing for {key}")
            runs.setdefault(tuple(key), {base: [], head: []})[exe].append((int(cpu), int(wall)))

writer = csv.writer(sys.stdout, lineterminator="\n")
writer.writerow(["case", "n", "m", "batch", "checksum", "timer", "base_median_ns", "head_median_ns",
                 "head/base", "base_batch_ns", "head_batch_ns"])
for key, samples in runs.items():
    if any(len(s) != 11 for s in samples.values()):
        raise ValueError(f"inconsistent results for {key}")
    for j, timer in enumerate(["cpu", "wall"]):
        rows = [[r[j] for r in samples[exe]] for exe in (base, head)]
        a, b = [statistics.median(r) / int(key[3]) for r in rows]
        writer.writerow([*key, timer, round(a, 2), round(b, 2), round(b / a, 4),
                         *[" ".join(map(str, r)) for r in rows]])
