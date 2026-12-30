"""Usage: python3 benchmark/perf_20261212_math2.py BASE_ROOT HEAD_ROOT [CXX]"""
import csv
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path


def stats(values):
    return [statistics.median(values), min(values), max(values), *values]


def main():
    roots = dict(zip(["base", "head"], sys.argv[1:3]))
    compiler = sys.argv[3] if len(sys.argv) > 3 else "g++"
    writer = csv.writer(sys.stdout, lineterminator="\n")
    fields = ["median_ns", "min_ns", "max_ns", "run1", "run2", "run3", "run4", "run5"]
    writer.writerow(["op", "input", "calls", "variant", "checksum", *fields, *["wall_" + k for k in fields]])
    with tempfile.TemporaryDirectory() as directory:
        for op in ("sieve", "sqrt"):
            source = Path(__file__).with_name(f"perf_20261212_math2_{op}.cpp")
            for variant, root in roots.items():
                subprocess.run([compiler, "-std=gnu++20", "-O2", "-DNDEBUG", "-I", root,
                                source, "-o", Path(directory) / variant], check=True)
            results = {}
            for trial in range(-1, 5):
                for variant in (roots if trial % 2 == 0 else reversed(roots)):
                    output = subprocess.check_output([Path(directory) / variant], text=True)
                    for row in output.splitlines():
                        name, calls, cpu, wall, digest = row.split()
                        previous, times = results.setdefault((name, calls), (digest, {v: [] for v in roots}))
                        if previous != digest:
                            raise ValueError((op, name, calls, digest, previous))
                        if trial >= 0:
                            times[variant].append((float(cpu), float(wall)))
            for (name, calls), (digest, times) in results.items():
                for variant, samples in times.items():
                    if len(samples) != 5:
                        raise ValueError((op, name, calls, variant, len(samples)))
                    cpu, wall = zip(*samples)
                    writer.writerow([op, name, calls, variant, digest, *stats(cpu), *stats(wall)])
            sys.stdout.flush()


if __name__ == "__main__":
    main()
