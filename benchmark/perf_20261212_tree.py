"""Run pairs of already compiled benchmark binaries, alternating which runs first."""
import csv
from statistics import median
import subprocess
import sys

base, head = sys.argv[1:]
writer = csv.writer(sys.stdout, lineterminator="\n")
writer.writerow(["target", "shape", "n", "batch", "checksum", "phase",
                 "base_min_ms", "base_median_ms", "base_max_ms",
                 "head_min_ms", "head_median_ms", "head_max_ms", "delta_pct"])
for target in ("rerooting", "linear", "hld", "static", "mixed", "vertex", "update"):
    large = 65536 if target in ("mixed", "vertex", "update") else 200000
    for n, batch in ((128, 128), (8192, 2), (large, 1)):
        for shape in ("random", "shuffled", "balanced", "star", "path"):
            args = [target, shape, str(n), str(batch), "20261212"]
            samples = [[], []]
            checksums = set()
            for i in range(8):
                for side in (i % 2, 1 - i % 2):
                    log = subprocess.check_output([(base, head)[side], *args])
                    build, ops, hz, checksum = map(int, log.split())
                    checksums.add(checksum)
                    if len(checksums) > 1 or build <= 0 or (target != "rerooting" and ops <= 0):
                        raise RuntimeError((args, checksums, log))
                    if i:
                        times = (build,) if target == "rerooting" else (build, ops, build + ops)
                        samples[side].append([t * 1000 / hz / batch for t in times])
            phases = ("all",) if target == "rerooting" else ("build", "ops", "total")
            for j, phase in enumerate(phases):
                a, b = ([run[j] for run in sample] for sample in samples)
                stats = [f"{fn(seq):.6f}" for seq in (a, b) for fn in (min, median, max)]
                writer.writerow([target, shape, n, batch, checksum, phase, *stats,
                                 f"{100 * (median(b) / median(a) - 1):.2f}"])
            sys.stdout.flush()
