"""Run from the repository root. Requires the two commits and, for lc, generated inputs."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

root = Path.cwd()
src = Path(__file__).resolve().parent / "callbacks.cpp"
base, head = "44daf967395dba1632ad1a25769c32746b4992ac", "5663c08c2f40fefdc0fd84a8bac3f0ec4881abe1"
path = "blueberry/graph/triangle-enumeration.hpp"
flags = ["-std=gnu++20", "-O2", "-DNDEBUG"]
writer = csv.writer(sys.stdout, lineterminator="\n")


def get(ref, name):
    return subprocess.check_output(["git", "show", ref + ":" + name], cwd=root, text=True)


def callbacks():
    text = get(head, "benchmark/perf_20261212_graph_next.cpp")
    text = text[:text.index("template<class Run>")] + """
#include <fstream>
template<class Run> void measure(const string& name, int n, const Edges& e, int, Run run) {
  if(name=="triangle-random" || name=="triangle-dense") {
    ofstream f(name + ".txt");
    f << n << ' ' << e.size() << '\\n';
    for(auto [u,v]:e) f << u << ' ' << v << '\\n';
  }
}
""" + text[text.index("int main()"):]
    Path("inputs.cpp").write_text(text)
    subprocess.run(["g++", *flags, "-I" + str(root), "inputs.cpp", "-o", "inputs"], check=True)
    subprocess.run(["./inputs"], check=True)
    names = ["base", "head", "pair", "sgn"]
    for v in names:
        subprocess.run(["g++", *flags, f'-DCANDIDATE="{v}.hpp"', "-I.", src, "-o", v], check=True)
    orders = [[0, 1, 3, 2], [1, 2, 0, 3], [2, 3, 1, 0], [3, 0, 2, 1]]
    writer.writerow("case,n,m,batch,hash,variant,round,cpu,wall".split(","))
    checks = {}
    for i in range(8):
        for j in orders[i % 4]:
            v = names[j]
            for row in csv.reader(subprocess.check_output(["./" + v], text=True).splitlines()):
                if checks.setdefault(row[0], row[1:5]) != row[1:5]:
                    raise ValueError(row)
                writer.writerow([*row[:5], v, i, *row[5:]])


def official(compiler, directory):
    for v in ("head", "uintS"):
        dest = Path(v + "-include") / path
        dest.parent.mkdir(parents=True)
        dest.write_text(Path(v + ".hpp").read_text())
        subprocess.run([compiler, *flags, "-I" + v + "-include", "-I" + str(root / ".deps/ac-library"),
                        root / "verify/graph/triangle-enumeration.test.cpp", "-o", v], check=True)
    writer.writerow("input,repeat,label,cpu_us,wall_us,sha".split(","))
    for name in ("max_complete_00", "max_random_00", "small_dense_01", "star_00"):
        ans = (directory / "out" / (name + ".out")).read_bytes().strip()
        for i in range(36):
            for v in (("head", "uintS") if i % 2 == 0 else ("uintS", "head")):
                with (directory / "in" / (name + ".in")).open("rb") as inp:
                    start = time.monotonic_ns()
                    p = subprocess.Popen(["./" + v], stdin=inp, stdout=subprocess.PIPE)
                    _, status, usage = os.wait4(p.pid, 0)
                    wall = (time.monotonic_ns() - start) // 1000
                    p.returncode = os.waitstatus_to_exitcode(status)
                    out = p.stdout.read()
                    if p.returncode or out.strip() != ans:
                        raise ValueError(name)
                    cpu = round((usage.ru_utime + usage.ru_stime) * 1e6)
                    writer.writerow([name, i, v, cpu, wall, hashlib.sha256(out).hexdigest()])


with tempfile.TemporaryDirectory() as tmp:
    os.chdir(tmp)
    h = get(head, path)
    Path("base.hpp").write_text(get(base, path))
    Path("head.hpp").write_text(h)
    orig = "if (degree[u] == degree[v]) return std::min(u, v);\n    return degree[u] < degree[v] ? u : v;"
    Path("pair.hpp").write_text(h.replace(orig, "return std::pair{degree[u],u} < std::pair{degree[v],v} ? u : v;"))
    Path("sgn.hpp").write_text(h.replace(orig, "return degree[u] < degree[v] + (u < v) ? u : v;"))
    u = h.replace("int begin =", "unsigned begin =").replace("int i = begin", "unsigned i = begin")
    u = u.replace("int v = out[i], next_begin =", "int v = out[i]; unsigned next_begin =")
    u = u.replace("int j = next_begin", "unsigned j = next_begin").replace("== u) emit", "!= u) continue;\n        emit")
    Path("uintS.hpp").write_text(u)
    if sys.argv[1] == "callbacks":
        callbacks()
    elif sys.argv[1] == "lc":
        official(sys.argv[2], root / sys.argv[3])
    elif sys.argv[1] == "candidate":
        dest = root / sys.argv[2] / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        with dest.open("x") as stream:
            stream.write(u)
    else:
        sys.exit("expected callbacks, candidate include_dir or lc compiler enumerate_triangles_dir")
