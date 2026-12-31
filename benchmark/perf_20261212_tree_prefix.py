"""Compare three solvers with Linux wait4. Pass a local vertex_add_path_sum directory."""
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
SOURCES = {
    "verify": ROOT / "verify/graph/heavy-light-decomposition-path.test.cpp",
    "split": ROOT / "benchmark/perf_20261212_tree_prefix_control.cpp",
}
OFFICIAL = ("max_random_00", "line_00", "almost_line_00", "long-path-decomposition_killer_00")
CASES = [
    ("random", 96, 16384, 50), ("random", 16384, 65536, 50),
    ("binary", 200000, 200000, 50), ("star", 200000, 200000, 50),
    ("chain", 200000, 200000, 50), ("hot", 200000, 200000, 50),
    ("random", 200000, 200000, 10), ("random", 200000, 200000, 90),
]


def generate(path, shape, n, q, update_pct):
    rng = random.Random(20261212)
    with path.open("w") as f:
        print(n, q, file=f)
        print(" ".join(str(rng.randrange(10**9 + 1)) for _ in range(n)), file=f)
        for v in range(1, n):
            p = {"binary": (v - 1) // 2, "chain": v - 1, "star": 0}.get(shape, rng.randrange(v))
            print(p, v, file=f)
        count = q * update_pct // 100
        types = [0] * count + [1] * (q - count)
        rng.shuffle(types)

        def vertex():
            return rng.randrange(8) if shape == "hot" and rng.randrange(10) else rng.randrange(n)

        for t in types:
            print(t, vertex(), vertex() if t else rng.randrange(10**9 + 1), file=f)


def execute(binary, source, expected):
    with source.open("rb") as stdin, tempfile.TemporaryFile() as out:
        start = time.perf_counter_ns()
        with subprocess.Popen([binary], stdin=stdin, stdout=out) as child:
            _, status, usage = os.wait4(child.pid, 0)
            child.returncode = os.waitstatus_to_exitcode(status)
        wall = (time.perf_counter_ns() - start) / 1e6
        out.seek(0)
        data = out.read()
        if child.returncode or (expected is not None and data != expected):
            raise RuntimeError((binary.name, source, child.returncode))
    return data, ((usage.ru_utime + usage.ru_stime) * 1000, wall, usage.ru_maxrss)


def compare(writer, binaries, source, expected):
    with source.open("rb") as f:
        n, q = map(int, f.readline().split())
    samples = {name: [] for name in binaries}
    names = list(binaries)
    for trial in range(7):
        offset = trial % len(names)
        for name in names[offset:] + names[:offset]:
            expected, values = execute(binaries[name], source, expected)
            if trial:
                samples[name].append(values)
    for name, rows in samples.items():
        for metric, measurements in zip(("cpu_ms", "wall_ms", "peak_kib"), zip(*rows)):
            stats = [round(fn(measurements), 3) for fn in (min, median, max)]
            writer.writerow([source.stem, n, q, sha256(expected).hexdigest(), name, metric,
                             *stats, " ".join(f"{x:.3f}" for x in measurements)])
    sys.stdout.flush()


def run(problem, headers, work):
    flags = [os.environ.get("CXX", "g++"), "-std=gnu++20", "-O2", "-DNDEBUG", "-Wall", "-Wextra",
             "-Werror", "-Wshadow", "-I", headers, "-isystem", os.environ.get("ACL_ROOT", ROOT / ".deps/ac-library")]
    source = work / "example.cpp"
    source.write_text(runpy.run_path(str(ROOT / "tests/test_perf_20261212_tree_prefix_random.py"))["example"]())
    sources = {**SOURCES, "prefix": source}
    binaries = {key: work / key for key in sources}
    for name, src in sources.items():
        subprocess.run([*flags, src, "-o", binaries[name]], check=True)
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(["case", "n", "q", "output_sha256", "solver", "metric", "min", "median", "max", "samples"])
    for case in OFFICIAL:
        compare(writer, binaries, problem / "in" / (case + ".in"), (problem / "out" / (case + ".out")).read_bytes())
    for shape, n, q, pct in CASES:
        path = work / f"{shape}_{n}_update{pct}.in"
        generate(path, shape, n, q, pct)
        compare(writer, binaries, path, None)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("problem", type=Path)
    parser.add_argument("--headers", type=Path, default=ROOT)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        run(args.problem, args.headers, Path(tmp))
