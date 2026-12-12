"""Run with BASE_ROOT HEAD_ROOT ACL_ROOT [CXX] on a CPU of your choice.

The C++ driver times public queries and their checksum, excluding generation.
Elapsed and process CPU times are in ns/query. One warmup, seven timed pairs.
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
    source = Path(__file__).with_suffix(".cpp")
    results = {}
    with tempfile.TemporaryDirectory() as tmp:
        for version, root in (("base", base), ("head", head)):
            subprocess.run([compiler, "-std=gnu++20", "-O2", "-DNDEBUG", "-I", root,
                            "-isystem", acl, source, "-o", Path(tmp) / version], check=True)
        for trial in range(8):
            for version in (("head", "base") if trial % 2 else ("base", "head")):
                output = subprocess.check_output([Path(tmp) / version], text=True)
                for line in output.splitlines():
                    name, calls, cpu, wall, digest = line.split()
                    expected, samples = results.setdefault((name, calls), (digest, {"base": [], "head": []}))
                    if expected != digest:
                        raise ValueError((name, calls, expected, digest))
                    if trial:
                        samples[version].append((float(cpu), float(wall)))
    writer = csv.writer(sys.stdout, lineterminator="\n")
    fields = ["median_ns", "min_ns", "max_ns", *(f"run{k}" for k in range(1, 8))]
    writer.writerow(["input", "calls", "variant", "checksum", *fields, *("wall_" + x for x in fields)])
    for (name, calls), (digest, samples) in results.items():
        for version, values in samples.items():
            if len(values) != 7:
                raise ValueError((name, version, len(values)))
            cpu, wall = zip(*values)
            writer.writerow([name, calls, version, digest, *summary(cpu), *summary(wall)])


if __name__ == "__main__":
    main()
