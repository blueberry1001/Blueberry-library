import os
from pathlib import Path
import random
import re
import shlex
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
MOD = 998244353


def example():
    page = (ROOT / "docs/graph/heavy-light-decomposition.md").read_text(encoding="utf-8")
    section = page.split('id="directed-edge-composition"')[1].split("</details>")[0]
    code, sample, expected = re.findall(r"```(?:cpp|text)\n(.*?)```", section, re.S)
    return code, sample, expected


def case(n, shape, rng):
    labels = list(range(n))
    rng.shuffle(labels)
    edges = []
    for i in range(1, n):
        parent = i - 1 if shape == "chain" else 0 if shape == "star" else rng.randrange(i)
        u, v = labels[parent], labels[i]
        edges.append((u, v) if rng.getrandbits(1) else (v, u))
    rng.shuffle(edges)
    adj = [{} for _ in range(n)]

    def assign(u, v):
        a, b, c, d = [rng.choice((0, 1, MOD - 1, rng.randrange(MOD))) for _ in range(4)]
        adj[u][v], adj[v][u] = (a, b), (c, d)
        return f"{a} {b} {c} {d}"

    initial = [f"{u} {v} {assign(u, v)}" for u, v in edges]
    queries, answers = [], []
    for step in range(5):
        if step and edges:
            i = rng.randrange(len(edges))
            queries.append(f"0 {i} {assign(*edges[i])}")
        for start in range(n):
            x = rng.randrange(MOD)
            order, values = [start], {start: x}
            for u in order:
                for v, (a, b) in adj[u].items():
                    if v not in values:
                        values[v] = (a * values[u] + b) % MOD
                        order.append(v)
            for v in range(n):
                queries.append(f"1 {start} {v} {x}")
                answers.append(str(values[v]))
    lines = [f"{n} {len(queries)}", *initial, *queries]
    return "\n".join(lines) + "\n", "\n".join(answers) + "\n"


class DirectedEdgeExampleTest(unittest.TestCase):
    def test_path_composition(self):
        code, sample, expected = example()
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "edges"
            subprocess.run([
                os.environ.get("CXX", "g++"), "-std=" + os.environ.get("CXX_STANDARD", "gnu++20"),
                *shlex.split(os.environ.get("CPPFLAGS", "")), "-O2", "-Wall", "-Wextra", "-Werror",
                *shlex.split(os.environ.get("CXXFLAGS", "")), "-I", ROOT,
                "-isystem", os.environ.get("ACL_ROOT", ROOT / ".deps/ac-library"),
                "-x", "c++", "-", "-o", exe,
            ], input=code, text=True, check=True, timeout=60)

            def run(data):
                return subprocess.run([exe], input=data, text=True, check=True,
                                      stdout=subprocess.PIPE, timeout=5).stdout

            self.assertEqual(run(sample), expected)
            rng = random.Random(20261212)
            for n in (1, 2, 3, 7, 13, 23):
                for shape in ("chain", "star", "random"):
                    with self.subTest(n=n, shape=shape):
                        data, answers = case(n, shape, rng)
                        self.assertEqual(run(data), answers)


if __name__ == "__main__":
    unittest.main()
