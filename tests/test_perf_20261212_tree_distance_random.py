import os
from pathlib import Path
import random
import shlex
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]


def example():
    page = (ROOT / "docs/graph/tree-diameter.md").read_text(encoding="utf-8")
    section = page.split('id="exact-distance"')[1].split("</details>")[0]
    return section.split("```cpp\n")[1].split("```")[0]


def case(n, shape, rng):
    labels = list(range(n))
    rng.shuffle(labels)
    edges = []
    adj = [[] for _ in labels]
    for v in range(1, n):
        p = {"chain": v - 1, "star": 0, "binary": (v - 1) // 2,
             "tripod": max(0, v - 3)}.get(shape, rng.randrange(v))
        u, w = sorted((labels[p], labels[v]))
        adj[u].append(w)
        adj[w].append(u)
        edges.append(f"{u + 1} {w + 1}")
    rng.shuffle(edges)
    dist = []
    for source in labels:
        d = [-1] * n
        d[source] = 0
        queue = [source]
        for v in queue:
            for w in adj[v]:
                if d[w] == -1:
                    d[w] = d[v] + 1
                    queue.append(w)
        dist.append(d)
    questions = [(i, k) for i in range(n) for k in range(1, n + 1)]
    rng.shuffle(questions)
    lines = [str(n), *edges, str(len(questions)), *(f"{labels[i] + 1} {k}" for i, k in questions)]
    return "\n".join(lines) + "\n", [(dist[i], k) for i, k in questions]


class ExactDistanceTest(unittest.TestCase):
    def test_example_against_bfs(self):
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "tree"
            subprocess.run([
                os.environ.get("CXX", "g++"), "-std=" + os.environ.get("CXX_STANDARD", "gnu++20"),
                *shlex.split(os.environ.get("CPPFLAGS", "")), "-O2", "-Wall", "-Wextra", "-Werror",
                *shlex.split(os.environ.get("CXXFLAGS", "")), "-I", ROOT, "-x", "c++", "-", "-o", exe,
            ], input=example(), text=True, check=True, timeout=60)
            single = "5\n1 2\n2 3\n3 4\n4 5\n1\n5 4\n"
            self.assertEqual(subprocess.check_output([exe], input=single, text=True, timeout=5), "1\n")
            rng = random.Random(20261212)
            shapes = ("chain", "star", "binary", "random")
            cases = [(n, shape) for n in (2, 7, 19, 43) for shape in shapes]
            for n, shape in [*cases, (102, "tripod")]:
                with self.subTest(n=n, shape=shape):
                    data, expected = case(n, shape, rng)
                    output = subprocess.check_output([exe], input=data, text=True, timeout=5).splitlines()
                    self.assertEqual(len(output), len(expected))
                    for line, (dist, k) in zip(output, expected):
                        v = int(line)
                        if v == -1:
                            self.assertNotIn(k, dist)
                        else:
                            self.assertTrue(1 <= v <= n)
                            self.assertEqual(dist[v - 1], k)


if __name__ == "__main__":
    unittest.main()
