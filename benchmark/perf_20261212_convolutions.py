"""Run with BASE_ROOT HEAD_ROOT ACL_ROOT [CXX].

n is the vector size, including index zero for divisor operations. The default
coefficient type is modint998244353. The i64 cases use integers in [-8, 8].
Times are totals for calls invocations. The first columns use process CPU
time, wall_* uses elapsed time. Input generation, setup copies for in-place
transforms, and hashing all outputs are outside both timers.
"""
import csv
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path


def cases():
    for n in (16, 128, 256, 1024, 4096, 65536, 262144, 1048576):
        yield "subset", n, "dense", max(1, 65536 // n)
    for shape in ("sparse", "negative", "same", "i64"):
        yield "subset", 65536, shape, 1

    for n in (2, 8, 59, 60, 61, 128, 129, 4096, 4097, 65536, 65537, 524288):
        yield "shift", n, "dense", max(1, 32768 // n)
    for n in (1, 2, 60, 61):
        yield "shift", n, "long", 1
    for shape in ("short1", "short60", "short61", "known", "overlap", "wrap", "sparse"):
        yield "shift", 65536, shape, 8 if shape == "known" else 1
    yield "shift", 10000, "wrap_long", 1
    yield "shift", 524288, "wrap", 1

    for op in ("gcd", "lcm"):
        for n in (8, 128, 129, 1023, 1024, 1025, 65536, 1000001):
            yield op, n, "dense", max(1, 300000 // n)
        for shape in ("sparse", "negative", "i64"):
            yield op, 65536, shape, 4
    for op in ("divisor_zeta", "divisor_mobius", "multiple_zeta", "multiple_mobius"):
        for n in (128, 1024, 65536, 1000001):
            yield op, n, "dense", max(1, 500000 // n)
        yield op, 4097, "i64", 100


def summary(values):
    return [statistics.median(values), min(values), max(values), *values]


def main():
    base, head, acl = sys.argv[1:4]
    compiler = sys.argv[4] if len(sys.argv) > 4 else "g++"
    source = Path(__file__).with_suffix(".cpp")
    writer = csv.writer(sys.stdout, lineterminator="\n")
    fields = ["median_ms", "min_ms", "max_ms", "run1", "run2", "run3", "run4", "run5"]
    writer.writerow(["op", "n", "input", "calls", "variant", "checksum", *fields,
                     *("wall_" + name for name in fields)])
    with tempfile.TemporaryDirectory() as tmp:
        variants = ["base", "head"]
        for variant, root in zip(variants, [base, head]):
            subprocess.run([compiler, "-std=gnu++20", "-O2", "-DNDEBUG", "-I", root,
                            "-isystem", acl, source, "-o", Path(tmp) / variant], check=True)
        for op, n, shape, calls in cases():
            cpu = {v: [] for v in variants}
            wall = {v: [] for v in variants}
            hashes = set()
            for trial in range(-1, 5):
                for v in (variants if trial % 2 == 0 else reversed(variants)):
                    command = [Path(tmp) / v, op, str(n), shape, str(calls)]
                    elapsed, digest, real = subprocess.check_output(command, text=True).split()
                    hashes.add(digest)
                    if len(hashes) != 1:
                        raise ValueError((op, n, shape, hashes))
                    if trial >= 0:
                        cpu[v].append(float(elapsed))
                        wall[v].append(float(real))
            for v in variants:
                writer.writerow([op, n, shape, calls, v, digest, *summary(cpu[v]), *summary(wall[v])])
            sys.stdout.flush()


if __name__ == "__main__":
    main()
