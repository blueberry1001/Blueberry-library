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
if mode not in ("api", "lc", "heap", "input", "recheck") or len(args) != (mode in ("lc", "input", "recheck")):
    sys.exit("expected api|lc|heap|input|recheck compiler base_include_dir [shortest_path_dir]")
source = "benchmark/perf_20261212_graph_csr.cpp"
if mode in ("lc", "recheck"):
    source = "verify/graph/shortest-path-csr.test.cpp"
if mode == "input":
    source = "benchmark/perf_20261212_graph_csr_input.cpp"
writer = csv.writer(sys.stdout, lineterminator="\n")
if mode == "heap":
    writer.writerow("case,n,m,checksum,retained,base_peak,head_peak".split(","))
elif mode == "input":
    writer.writerow("case,n,m,checksum,repeat,order,base_cpu_ns,head_cpu_ns,base_wall_ns,head_wall_ns,base_kib,head_kib".split(","))
else:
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
                raise ValueError("different inputs or edge sequences")
        for key in keys:
            pair(key, i, order, {label: rows[label][key] for label in order})


def build_once(exe, root):
    hashes = json.loads((root / "hash.json").read_text())
    for name in ("line_00", "max_star_00", "sparse_random_00", "max_sparse_random_00",
                 "grid_random_00", "max_dense_random_00", "wrong_dijkstra_killer_01"):
        inp = root / "in" / (name + ".in")
        if hashlib.sha256(inp.read_bytes()).hexdigest() != hashes[inp.name]:
            raise ValueError(inp)
        with inp.open() as f:
            n, m, _, _ = f.readline().split()
        ref = None
        for i in range(-1, 12):
            order = "BA" if i >= 0 and i % 2 else "AB"
            data = {}
            for label in order:
                with inp.open("rb") as src:
                    row = subprocess.check_output([exe[label]], stdin=src, text=True)
                h, cpu, wall, peak = map(int, row.split(","))
                if ref is None:
                    ref = h
                if h != ref or min(cpu, wall, peak) <= 0:
                    raise ValueError(f"failed construction for {name}")
                data[label] = (cpu, wall, peak)
            if i >= 0:
                a, u, x = data["A"]
                b, v, y = data["B"]
                timings.setdefault(name, []).append((a, b))
                writer.writerow([name, n, m, ref, i, order, a, b, u, v, x, y])
        sys.stdout.flush()


def official(exe, root, output):
    hashes = json.loads((root / "hash.json").read_text())
    files = sorted((root / "in").glob("*.in"))
    if {p.name for p in files} != {name for name in hashes if name.endswith(".in")}:
        raise ValueError("incomplete inputs")
    repeats = 8
    if mode == "recheck":
        repeats = 16
        cases = ("example_01", "small_01", "max_sparse_random_02", "sparse_random_00")
        files = [root / "in" / (case + ".in") for case in cases]
    for inp in files:
        expected = root / "out" / (inp.stem + ".out")
        for path in (inp, expected):
            if hashlib.sha256(path.read_bytes()).hexdigest() != hashes[path.name]:
                raise ValueError(path)
        with inp.open() as f:
            n, m, _, _ = f.readline().split()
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
                        *(["-DCSR_HEAP"] if mode == "heap" else []), "-I" + include, "-I.", "-isystem",
                        ".deps/ac-library", source, "-o", exe[label]], check=True)
    if mode == "heap":
        tables = []
        for label in "AB":
            rows = csv.DictReader(subprocess.check_output([exe[label]], text=True).splitlines())
            tables.append({tuple(row[k] for k in ["case", "n", "m", "checksum", "retained_bytes"]):
                           int(row["peak_bytes"]) for row in rows})
        a, b = tables
        if not a or a.keys() != b.keys():
            raise ValueError("different graphs or object sizes")
        for key in a:
            writer.writerow([*key, a[key], b[key]])
    elif mode == "input":
        build_once(exe, Path(args[0]))
    elif mode == "api":
        api(exe)
    else:
        official(exe, Path(args[0]), Path(tmp) / "output")
for name, series in timings.items():
    a, b = [median(x) / 1e6 for x in zip(*series)]
    q1, change, q3 = quantiles([100 * (b / a - 1) for a, b in series], method="inclusive")
    print(f"{name:22s} {a:9.5f} -> {b:9.5f} ms {change:+6.1f}% [{q1:+5.1f}, {q3:+5.1f}]", file=sys.stderr)
