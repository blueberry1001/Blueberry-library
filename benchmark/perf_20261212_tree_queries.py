"""Compare main, PR #101 and the candidate at different numbers of queries."""
import csv
from statistics import median
import subprocess
import sys


def workloads():
    for target, focus in [("linear", "shuffled"), ("hld", "path")]:
        for n, q, batch in [
            (128, 8192, 12),
            (8192, 1024, 32),
            (8192, 8192, 12),
            (8192, 65536, 8),
            (8192, 524288, 1),
            (200000, 25000, 1),
            (200000, 1000000, 1),
        ]:
            yield target, focus, n, q, batch
        for shape in ("path", "star", "balanced", "random", "shuffled"):
            yield target, shape, 200000, 200000, 1


def measure(binaries, target, shape, n, q, batch):
    args = [target, shape, str(n), str(batch), "20261212", str(q)]
    samples = [[] for _ in binaries]
    checksums = set()
    for repeat in range(10):
        for offset in range(len(binaries)):
            i = (repeat + offset) % len(binaries)
            line = subprocess.check_output([binaries[i], *args])
            build, ops, hz, checksum = map(int, line.split())
            checksums.add(checksum)
            if len(checksums) != 1 or min(build, ops, hz) <= 0:
                raise RuntimeError((args, checksums, line))
            if repeat:
                samples[i].append([ticks * 1000 / hz / batch for ticks in (build, ops, build + ops)])
    for idx, phase in enumerate(("build", "ops", "total")):
        values = [[run[idx] for run in variant] for variant in samples]
        stats = [f"{fn(data):.6f}" for data in values for fn in (min, median, max)]
        delta = 100 * (median(values[2]) / median(values[1]) - 1)
        yield [target, shape, n, q, batch, checksum, phase, *stats, f"{delta:.2f}"]


if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit("Expected three binaries in order main, PR #101, candidate")
    writer = csv.writer(sys.stdout, lineterminator="\n")
    columns = [f"{v}_{stat}_ms" for v in ("main", "pr101", "head")
               for stat in ("min", "median", "max")]
    writer.writerow(["target", "shape", "n", "q", "batch", "checksum", "phase",
                     *columns, "delta_vs_pr101_pct"])
    for workload in workloads():
        writer.writerows(measure(sys.argv[1:], *workload))
        sys.stdout.flush()
