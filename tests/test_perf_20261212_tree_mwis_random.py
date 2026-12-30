import os
from pathlib import Path
import random
import re
import shlex
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]


def example():
    page = (ROOT / "docs/graph/static-top-tree.md").read_text(encoding="utf-8")
    section = page.split('id="weighted-independent-set"')[1].split("</details>")[0]
    code, sample, expected = re.findall(r"```(?:cpp|text)\n(.*?)```", section, re.S)
    return code, sample, expected


class StaticTopTreeExampleTest(unittest.TestCase):
    def test_weight_updates(self):
        code, sample, expected = example()
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "mwis"
            subprocess.run([
                os.environ.get("CXX", "g++"), "-std=" + os.environ.get("CXX_STANDARD", "gnu++20"),
                *shlex.split(os.environ.get("CPPFLAGS", "")), "-O2", "-Wall", "-Wextra", "-Werror",
                *shlex.split(os.environ.get("CXXFLAGS", "")), "-I", ROOT, "-x", "c++", "-", "-o", exe,
            ], input=code, text=True, check=True, timeout=60)

            def run(data):
                return subprocess.run([exe], input=data, text=True, check=True,
                                      stdout=subprocess.PIPE, timeout=5).stdout

            self.assertEqual(run(sample), expected)
            rng = random.Random(20261212)
            for n in range(1, 12):
                for shape in ("chain", "star", "random"):
                    with self.subTest(n=n, shape=shape):
                        labels = list(range(n))
                        rng.shuffle(labels)
                        edges = []
                        for i in range(1, n):
                            j = i - 1 if shape == "chain" else 0 if shape == "star" else rng.randrange(i)
                            edges.append((labels[i], labels[j]))
                        rng.shuffle(edges)
                        independent = []
                        for mask in range(1 << n):
                            subset = {i for i in range(n) if mask & (1 << i)}
                            if all(u not in subset or v not in subset for u, v in edges):
                                independent.append(subset)
                        w = [-1] * n
                        queries = [(0, -1)] + [(i, 10**9) for i in range(n)]
                        queries += [(rng.randrange(n), rng.randint(-10**9, 10**9)) for _ in range(20)]
                        lines = [f"{n} {len(queries)}", " ".join(map(str, w))]
                        lines.extend(f"{u+1} {v+1}" for u, v in edges)
                        answers = []
                        for v, x in queries:
                            lines.append(f"{v+1} {x}")
                            w[v] = x
                            answers.append(max(sum(w[i] for i in s) for s in independent))
                        self.assertEqual(run("\n".join(lines) + "\n"), "".join(f"{a}\n" for a in answers))


if __name__ == "__main__":
    unittest.main()
