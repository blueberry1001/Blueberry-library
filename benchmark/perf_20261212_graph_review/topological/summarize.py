"""Summarize CPU microseconds per call in the supplied topological sort CSV files."""
import csv
import statistics
import sys
from pathlib import Path

out = csv.writer(sys.stdout, lineterminator="\n")
out.writerow(["file", "case", "variant", "min_us", "median_us", "max_us", "ratio", "q1_paired", "q3_paired"])
for arg in sys.argv[1:]:
    path = Path(arg)
    results = {}
    with path.open(newline="") as source:
        for shape, n, m, batch, variant, run, us in csv.reader(source):
            dest = results.setdefault((shape, n, m, batch), {}).setdefault(variant, {})
            if int(run) in dest or float(us) <= 0:
                raise ValueError("invalid timing")
            dest[int(run)] = float(us)
    for (shape, *_), versions in results.items():
        base = versions["base"]
        for name, samples in versions.items():
            if samples.keys() != base.keys():
                raise ValueError("different repetitions")
            q1, _, q3 = statistics.quantiles([samples[i] / base[i] for i in base], method="inclusive")
            times = samples.values()
            med = statistics.median(times)
            out.writerow([path.name, shape, name, min(times), med, max(times),
                          round(med / statistics.median(base.values()), 3), round(q1, 3), round(q3, 3)])
