import os
from pathlib import Path
import random
import shlex
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]


def example():
    page = (ROOT / "docs/graph/heavy-light-decomposition.md").read_text(encoding="utf-8")
    section = page.split('id="vertex-add-root-prefix"')[1].split("</details>")[0]
    return section.split("```cpp\n")[1].split("```")[0]


def case(n, shape, rng):
    a = [10**9 if v % 2 == 0 else rng.randrange(10**9) for v in range(n)]
    adj = [[] for _ in a]
    lines = [" ".join(map(str, a))]
    for v in range(1, n):
        p = v - 1 if shape == "chain" else 0 if shape == "star" else rng.randrange(v)
        adj[p].append(v)
        adj[v].append(p)
        lines.append(f"{v} {p}")
    queries, answers = [], []
    for v, x in [(None, 0), (0, 10**9), (n - 1, 10**9), (rng.randrange(n), rng.randrange(10**9))]:
        if v is not None:
            a[v] += x
            queries.append(f"0 {v} {x}")
        for start in range(n):
            order = [(start, -1, a[start])]
            for u, parent, value in order:
                queries.append(f"1 {start} {u}")
                answers.append(str(value))
                for to in adj[u]:
                    if to != parent:
                        order.append((to, u, value + a[to]))
    data = "\n".join([f"{n} {len(queries)}", *lines, *queries]) + "\n"
    return data, "\n".join(answers) + "\n"


class VertexSumExampleTest(unittest.TestCase):
    def test_updates_and_path_sums(self):
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "tree"
            subprocess.run([
                os.environ.get("CXX", "g++"), "-std=" + os.environ.get("CXX_STANDARD", "gnu++20"),
                *shlex.split(os.environ.get("CPPFLAGS", "")), "-O2", "-Wall", "-Wextra", "-Werror",
                *shlex.split(os.environ.get("CXXFLAGS", "")), "-I", ROOT, "-x", "c++", "-", "-o", exe,
            ], input=example(), text=True, check=True, timeout=60)
            rng = random.Random(20261212)
            for n in (1, 2, 7, 24, 41):
                for shape in ("chain", "star", "random"):
                    with self.subTest(n=n, shape=shape):
                        data, answers = case(n, shape, rng)
                        result = subprocess.run([exe], input=data, text=True, stdout=subprocess.PIPE,
                                                check=True, timeout=5)
                        self.assertEqual(result.stdout, answers)


if __name__ == "__main__":
    unittest.main()
