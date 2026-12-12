"""Usage: python3 benchmark/perf_20261212_poly.py BASE_ROOT HEAD_ROOT ACL_ROOT [CXX]"""
import csv
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path


def cases():
    for op in ("inv", "log", "exp", "sqrt", "pow"):
        for n in (8, 64, 65, 128, 4096, 65537, 500000):
            yield op, n, "dense", max(1, (80000 if op in ("inv", "log") else 24000) // n)
        yield op, 32768, "zero", 1
        yield op, 32768, "negative", 1
    for op in ("inv", "log"):
        for shape in ("short", "long"):
            yield op, 32768, shape, 2
    for n in (98304, 98305):
        yield "exp", n, "dense", 1
    yield "sqrt", 131072, "shift", 1
    yield "sqrt", 500000, "reject", 10000
    yield "sqrt_with", 131072, "dense", 1
    for d, repeat in ((1, 2000), (8, 500), (59, 10), (60, 20), (61, 20), (128, 6),
                      (1000, 2), (4096, 1), (100000, 1)):
        yield "kth", d, "dense", repeat
    for shape in ("sparse", "max", "near"):
        yield "kth", 4096, shape, 1
    yield "kth", 100000, "near", 1


def main():
    base, head, acl = sys.argv[1:4]
    compiler = sys.argv[4] if len(sys.argv) > 4 else "g++"
    source = Path(__file__).with_suffix(".cpp")
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(["op", "n", "input", "calls", "variant", "checksum", "median_ms",
                     "min_ms", "max_ms", "run1", "run2", "run3", "run4", "run5"])
    with tempfile.TemporaryDirectory() as tmp:
        variants = ["base", "head"]
        for variant, root in zip(variants, [base, head]):
            subprocess.run([compiler, "-std=gnu++20", "-O2", "-DNDEBUG", "-I", root,
                            "-isystem", acl, source, "-o", Path(tmp) / variant], check=True)
        for op, n, shape, calls in cases():
            times = {v: [] for v in variants}
            hashes = set()
            for trial in range(-1, 5):
                for v in (variants if trial % 2 == 0 else reversed(variants)):
                    out = subprocess.check_output([Path(tmp) / v, op, str(n), shape, str(calls)], text=True)
                    elapsed, digest = out.split()
                    hashes.add(digest)
                    if len(hashes) != 1:
                        raise ValueError((op, n, shape, hashes))
                    if trial >= 0:
                        times[v].append(float(elapsed))
            for v, values in times.items():
                writer.writerow([op, n, shape, calls, v, digest, statistics.median(values),
                                 min(values), max(values), *values])
            sys.stdout.flush()


if __name__ == "__main__":
    main()
