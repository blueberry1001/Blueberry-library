"""Time ABC267 F solvers including I/O on Linux. Validate with rerooting and binary lifting."""
import argparse
import csv
from hashlib import sha256
import os
from pathlib import Path
import random
import runpy
from statistics import median
import subprocess
import sys
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]
SOLVERS = ("hld", "twice", "branch")
CASES = [
    ("random", 64, 200000), ("random", 8192, 65536), ("random", 200000, 16),
    *((case, 200000, 200000) for case in
      ("chain", "star", "binary", "broom", "random", "permuted", "hot", "uniform")),
]


def generate(path, shape, n, q):
    rng = random.Random(20261212)
    depth = [0] * n
    labels = list(range(1, n + 1))
    if shape == "permuted":
        rng.shuffle(labels)
    with path.open("w") as f:
        print(n, file=f)
        for v in range(1, n):
            p = {"chain": v - 1, "star": 0, "binary": (v - 1) // 2,
                 "broom": min(v - 1, n // 2)}.get(shape, rng.randrange(v))
            depth[v] = depth[p] + 1
            print(*sorted((labels[p], labels[v])), file=f)
        print(q, file=f)
        limit = n if shape == "uniform" else min(n, (3 * max(depth) + 1) // 2)
        for _ in range(q):
            v = rng.randrange(8 if shape == "hot" else n)
            print(labels[v], rng.randint(1, limit), file=f)


def execute(binary, path):
    with path.open("rb") as stdin, tempfile.TemporaryFile() as out:
        start = time.perf_counter_ns()
        with subprocess.Popen([binary], stdin=stdin, stdout=out) as child:
            _, status, usage = os.wait4(child.pid, 0)
            child.returncode = os.waitstatus_to_exitcode(status)
        wall = (time.perf_counter_ns() - start) / 1e6
        if child.returncode:
            raise RuntimeError((binary.name, path, child.returncode))
        out.seek(0)
        return out.read(), ((usage.ru_utime + usage.ru_stime) * 1000, wall)


def compare(work, writer, shape, n, q):
    path = work / f"{shape}-{n}-{q}.in"
    generate(path, shape, n, q)
    samples = {name: [] for name in SOLVERS}
    hashes = {}
    for trial in range(7):
        offset = trial % len(SOLVERS)
        for name in SOLVERS[offset:] + SOLVERS[:offset]:
            data, times = execute(work / name, path)
            digest = sha256(data).hexdigest()
            if not trial:
                subprocess.run([work / "check", path], input=data, check=True)
                hashes[name] = digest
            elif digest != hashes[name]:
                raise RuntimeError((name, path, "unstable output"))
            else:
                samples[name].append(times)
    for name, rows in samples.items():
        for metric, measurements in zip(("cpu_ms", "wall_ms"), zip(*rows)):
            stats = [round(fn(measurements), 3) for fn in (min, median, max)]
            writer.writerow([shape, n, q, hashes[name], name, metric,
                             *stats, " ".join(f"{x:.3f}" for x in measurements)])
    sys.stdout.flush()


def run(work, headers):
    flags = [os.environ.get("CXX", "g++"), "-std=gnu++20", "-O2", "-DNDEBUG",
             "-Wall", "-Wextra", "-Wshadow", "-Werror", "-I", headers]
    example = runpy.run_path(str(ROOT / "tests/test_perf_20261212_tree_distance_random.py"))["example"]()
    (work / "branch.cpp").write_text(example)
    for name in (*SOLVERS, "check"):
        src = work / "branch.cpp" if name == "branch" else Path(__file__).with_name(f"{Path(__file__).stem}_{name}.cpp")
        subprocess.run([*flags, src, "-o", work / name], check=True)
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(["case", "n", "q", "output_sha256", "solver", "metric", "min", "median", "max", "samples"])
    for params in CASES:
        compare(work, writer, *params)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--headers", type=Path, default=ROOT)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp), args.headers)
