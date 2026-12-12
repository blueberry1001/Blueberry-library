"""Run with BASE_ROOT HEAD_ROOT ACL_ROOT [CXX] [--official-root PROBLEMS_ROOT].

eval uses n coefficients and m points. interp uses n = m distinct points.
sparse retains every 64th coefficient or value, plus the leading coefficient
for eval. repeat cycles through 7 points and same repeats zero. roots forces
the first 12 values to vanish. grid uses consecutive points starting at zero.
CPU and wall times in ms include calls invocations. Generation, file I/O,
Horner spot checks and hashing all coefficients are outside both timers.
"""
import argparse
import csv
import hashlib
import json
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path


def cases(official=False):
    for op in ("eval", "interp"):
        for n in (1, 8, 31, 32, 33, 60, 61, 64, 65, 128, 129, 256, 257, 1024,
                  4096, 4097, 16384, 65537, 131072):
            budget = 65536 if op == "eval" and n <= 32 else 8192
            yield op, n, n, "dense", max(1, budget // n)
        for shape in ("sparse", "zero", "grid"):
            yield op, 10007, 10007, shape, 1
        if official:
            yield op, 131072, 131072, "max_random_00", 1
    for short in (1, 2, 8, 32, 33, 64, 65):
        yield "eval", short, 131072, "dense", 4 if short <= 2 else 1
        yield "eval", 131072, short, "dense", 4 if short == 1 else 1
    for n, m in ((100003, 17707), (17707, 100003), (257, 4097), (4097, 257),
                 (4096, 257), (4130, 257), (4352, 255), (4352, 256), (4352, 273), (131073, 257)):
        yield "eval", n, m, "dense", 1
    for shape in ("repeat", "same", "roots"):
        yield "eval", 16385, 16385, shape, 1
    yield "interp", 16385, 16385, "quadratic", 1


def official_case(root, op, shape):
    problem = "multipoint_evaluation" if op == "eval" else "polynomial_interpolation"
    directory = root / "polynomial" / problem
    hashes = json.loads((directory / "hash.json").read_text())
    source = directory / "in" / (shape + ".in")
    expected = directory / "out" / (shape + ".out")
    for path in (source, expected):
        if hashlib.sha256(path.read_bytes()).hexdigest() != hashes[path.name]:
            raise ValueError(f"Unexpected fixture hash for {path}")
    digest = 0
    for value in expected.read_bytes().split():
        digest = (digest * 1000003 + int(value)) % (1 << 64)
    return source, str(digest)


def summary(values):
    return [statistics.median(values), min(values), max(values), *values]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base")
    parser.add_argument("head")
    parser.add_argument("acl")
    parser.add_argument("compiler", nargs="?", default="g++")
    parser.add_argument("--official-root", type=Path)
    args = parser.parse_args()
    writer = csv.writer(sys.stdout, lineterminator="\n")
    fields = ["median_ms", "min_ms", "max_ms", "run1", "run2", "run3", "run4", "run5"]
    writer.writerow(["op", "n", "m", "input", "calls", "variant", "checksum", *fields,
                     *("wall_" + name for name in fields)])
    source = Path(__file__).with_suffix(".cpp")
    with tempfile.TemporaryDirectory() as tmp:
        variants = ["base", "head"]
        for variant, root in zip(variants, [args.base, args.head]):
            subprocess.run([args.compiler, "-std=gnu++20", "-O2", "-DNDEBUG", "-I", root,
                            "-isystem", args.acl, source, "-o", Path(tmp) / variant], check=True)
        for op, n, m, shape, calls in cases(args.official_root is not None):
            cpu = {v: [] for v in variants}
            wall = {v: [] for v in variants}
            hashes = set()
            params = [op, str(n), str(m), shape, str(calls)]
            if shape == "max_random_00":
                path, expected = official_case(args.official_root, op, shape)
                params.append(path)
                hashes.add(expected)
            for trial in range(-1, 5):
                for v in (variants if trial % 2 == 0 else reversed(variants)):
                    output = subprocess.check_output([Path(tmp) / v, *params], text=True)
                    elapsed, digest, real = output.split()
                    hashes.add(digest)
                    if len(hashes) != 1:
                        raise ValueError((op, n, m, shape, v, trial, hashes))
                    if trial >= 0:
                        cpu[v].append(float(elapsed))
                        wall[v].append(float(real))
            for v in variants:
                writer.writerow([op, n, m, shape, calls, v, digest, *summary(cpu[v]), *summary(wall[v])])
            sys.stdout.flush()


if __name__ == "__main__":
    main()
