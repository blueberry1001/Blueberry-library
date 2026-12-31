"""Run with BASE_ROOT HEAD_ROOT ACL_ROOT [CXX].

The first three numeric inputs describe the number of polynomials, sum of
degrees (including trailing zeros), and calls. Timings cover all calls with
moved inputs, excluding data generation, setup copies, and output hashing.
The primary columns use process CPU time. wall_* uses elapsed time.
"""
import csv
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path


def summary(values):
    return [statistics.median(values), min(values), max(values), *values]


def main():
    base, head, acl = sys.argv[1:4]
    compiler = sys.argv[4] if len(sys.argv) > 4 else "g++"
    variants = ["base", "head"]
    source = Path(__file__).with_suffix(".cpp")
    results = {}
    with tempfile.TemporaryDirectory() as tmp:
        for variant, root in zip(variants, [base, head]):
            subprocess.run([compiler, "-std=gnu++20", "-O2", "-DNDEBUG", "-I", root,
                            "-isystem", acl, source, "-o", Path(tmp) / variant], check=True)
        for trial in range(-1, 5):
            for variant in (variants if trial % 2 == 0 else reversed(variants)):
                output = subprocess.check_output([Path(tmp) / variant], text=True)
                for line in output.splitlines():
                    shape, n, degree, calls, digest, cpu, wall = line.split()
                    key = shape, n, degree, calls
                    previous, samples = results.setdefault(key, (digest, {v: [] for v in variants}))
                    if digest != previous:
                        raise ValueError((key, digest, previous))
                    if trial >= 0:
                        samples[variant].append((float(cpu), float(wall)))
    writer = csv.writer(sys.stdout, lineterminator="\n")
    fields = ["median_ms", "min_ms", "max_ms", "run1", "run2", "run3", "run4", "run5"]
    writer.writerow(["input", "n", "degree", "calls", "variant", "checksum", *fields,
                     *("wall_" + name for name in fields)])
    for key, (digest, samples) in results.items():
        for variant, values in samples.items():
            if len(values) != 5:
                raise ValueError((key, variant, len(values)))
            cpu, wall = zip(*values)
            writer.writerow([*key, variant, digest, *summary(cpu), *summary(wall)])


if __name__ == "__main__":
    main()
