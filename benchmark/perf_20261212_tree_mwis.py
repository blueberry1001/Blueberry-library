"""Run from the repository root with python3 benchmark/perf_20261212_tree_mwis.py."""
import csv
from hashlib import sha256
import os
from pathlib import Path
import random
from resource import RUSAGE_CHILDREN, getrusage
import runpy
from statistics import median
import subprocess
import sys
import tempfile
import time


def workload(n, q, shape):
    rng = random.Random(20261212)
    label = list(range(1, n + 1))
    rng.shuffle(label)
    edges = []
    for i in range(1, n):
        if shape == "chain":
            p = i - 1
        elif shape == "star":
            p = 0
        elif shape == "binary":
            p = (i - 1) // 2
        else:
            p = rng.randrange(i)
        edges.append(f"{label[i]} {label[p]}")
    rng.shuffle(edges)
    values = " ".join(str(rng.randint(-100, 100)) for _ in range(n))
    lines = [f"{n} {q}", values, *edges]
    for _ in range(q):
        v = label[rng.randrange(8)] if shape == "hot" and rng.randrange(10) else rng.randint(1, n)
        lines.append(f"{v} {rng.randint(-100, 100)}")
    return ("\n".join(lines) + "\n").encode()


def cpu_time():
    usage = getrusage(RUSAGE_CHILDREN)
    return usage.ru_utime + usage.ru_stime


def compare(programs):
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(["shape", "n", "q", "output_sha256", "solver", "clock", "min_ms", "median_ms", "max_ms", "samples_ms"])
    for n, q, shapes in [(96, 4096, ["random"]), (4096, 4096, ["random", "chain", "star", "binary", "hot"]),
                         (100000, 1, ["random"]), (100000, 256, ["random", "chain", "star"])]:
        for shape in shapes:
            data = workload(n, q, shape)
            expected = None
            timings = [[], []]
            for trial in range(8):
                for side in (trial % 2, 1 - trial % 2):
                    cpu = cpu_time()
                    start = time.perf_counter_ns()
                    out = subprocess.check_output([programs[side]], input=data, timeout=60)
                    elapsed = (time.perf_counter_ns() - start) / 1e6
                    cpu_ms = (cpu_time() - cpu) * 1000
                    if len(out.splitlines()) != q or (expected is not None and out != expected):
                        raise RuntimeError((shape, n, q, trial, side))
                    expected = out
                    if trial:
                        timings[side].append((cpu_ms, elapsed))
            for path, samples in zip(programs, timings):
                for clock, times in zip(("cpu", "wall"), zip(*samples)):
                    stats = [f"{fn(times):.4f}" for fn in (min, median, max)]
                    writer.writerow([shape, n, q, sha256(expected).hexdigest(), path.name, clock,
                                     *stats, " ".join(f"{ms:.4f}" for ms in times)])


if __name__ == "__main__":
    code, _, _ = runpy.run_path("tests/test_perf_20261212_tree_mwis_random.py")["example"]()
    flags = [os.environ.get("CXX", "g++"), "-std=gnu++20", "-O2", "-DNDEBUG", "-I."]
    with tempfile.TemporaryDirectory() as tmp:
        rebuild, example = Path(tmp) / "rebuild", Path(tmp) / "example"
        subprocess.run([*flags, "benchmark/perf_20261212_tree_mwis_rebuild.cpp", "-o", rebuild], check=True)
        subprocess.run([*flags, "-x", "c++", "-", "-o", example], input=code, text=True, check=True)
        compare([rebuild, example])
