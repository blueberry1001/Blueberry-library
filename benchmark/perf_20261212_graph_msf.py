"""Linux paired measurements, from the repository root with the ACL headers installed."""
import csv
import hashlib
import json
import os
from pathlib import Path
from statistics import median, quantiles
import subprocess
import sys
import tempfile
import time

mode, compiler, base, *args = sys.argv[1:]
if mode not in ("api", "lc", "recheck") or len(args) != (mode != "api"):
    sys.exit("expected api|lc|recheck compiler base_include_dir [minimum_spanning_tree_dir]")
source = "benchmark/perf_20261212_graph_msf.cpp" if mode == "api" else "verify/graph/minimum-spanning-forest.test.cpp"
writer = csv.writer(sys.stdout, lineterminator="\n")
writer.writerow("case,n,m,batch,checksum,repeat,order,base_cpu_ns,head_cpu_ns,base_wall_ns,head_wall_ns".split(","))
timings = {}


def pair(inputs, i, order, data):
    name, n, m, batch, checksum = inputs
    if set(data) != {"A", "B"} or min(*data["A"], *data["B"]) <= 0:
        raise ValueError(f"missing timing for {name}")
    a, u = data["A"]
    b, v = data["B"]
    timings.setdefault(name, []).append((a / int(batch), b / int(batch)))
    writer.writerow([*inputs, i, order, a, b, u, v])


def api(exe):
    keys = None
    for i in range(12):
        order = "BA" if i % 2 else "AB"
        rows = {}
        for label in order:
            output = subprocess.check_output([exe[label]], text=True)
            rows[label] = {tuple(key): (int(cpu), int(wall)) for *key, cpu, wall in csv.reader(output.splitlines())}
            if keys is None:
                keys = rows[label].keys()
            if not keys or rows[label].keys() != keys:
                raise ValueError("different inputs, costs or edge sequences")
        for key in keys:
            pair(key, i, order, {label: rows[label][key] for label in order})


def official(exe, root, output):
    hashes = json.loads((root / "hash.json").read_text())
    files = sorted((root / "in").glob("*.in"))
    if {p.name for p in files} != {name for name in hashes if name.endswith(".in")}:
        raise ValueError("incomplete inputs")
    repeats = 8
    if mode == "recheck":
        repeats = 16
        files = [root / "in" / (case + ".in") for case in ("small_c01_00", "complete_random_02", "complete_max_00")]
    for inp in files:
        expected = root / "out" / (inp.stem + ".out")
        for path in (inp, expected):
            if hashlib.sha256(path.read_bytes()).hexdigest() != hashes[path.name]:
                raise ValueError(path)
        with inp.open() as f:
            n, m = f.readline().split()
        ref = None
        for i in range(-1, repeats):
            order = "BA" if i >= 0 and i % 2 else "AB"
            data = {}
            for label in order:
                with inp.open("rb") as src, output.open("wb") as dst:
                    start = time.monotonic_ns()
                    child = subprocess.Popen([exe[label]], stdin=src, stdout=dst)
                    _, status, usage = os.wait4(child.pid, 0)
                    wall = time.monotonic_ns() - start
                    child.returncode = os.waitstatus_to_exitcode(status)
                    if child.returncode:
                        raise RuntimeError(f"{label} failed for {inp}")
                if i == -1:
                    subprocess.run([root / "checker", inp, output, expected], check=True, capture_output=True)
                digest = hashlib.sha256(output.read_bytes()).hexdigest()
                if ref is None:
                    ref = digest
                if ref != digest:
                    raise ValueError(f"different output for {inp.stem}")
                data[label] = (round((usage.ru_utime + usage.ru_stime) * 1e9), wall)
            if i >= 0:
                pair((inp.stem, n, m, 1, ref), i, order, data)
        sys.stdout.flush()


with tempfile.TemporaryDirectory() as tmp:
    exe = {}
    for label, include in (("A", base), ("B", ".")):
        exe[label] = Path(tmp) / label
        subprocess.run([compiler, "-std=gnu++20", "-O2", "-DNDEBUG", "-Wall", "-Wextra", "-Wshadow", "-Werror",
                        "-I" + include, "-isystem", ".deps/ac-library", source, "-o", exe[label]], check=True)
    if mode == "api":
        api(exe)
    else:
        official(exe, Path(args[0]), Path(tmp) / "output")
for name, series in timings.items():
    a, b = [median(x) / 1e6 for x in zip(*series)]
    q1, change, q3 = quantiles([100 * (b / a - 1) for a, b in series], method="inclusive")
    print(f"{name:22s} {a:9.5f} -> {b:9.5f} ms {change:+6.1f}% [{q1:+5.1f}, {q3:+5.1f}]", file=sys.stderr)
