import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class TreePerformanceTest(unittest.TestCase):
    def test_tree_regressions(self):
        root = Path(__file__).resolve().parents[1]
        source = root / "benchmark/perf_20261212_tree_check.cpp"
        with tempfile.TemporaryDirectory() as work:
            binary = Path(work) / "tree"
            subprocess.run([
                os.environ.get("CXX", "g++"),
                "-std=" + os.environ.get("CXX_STANDARD", "gnu++20"),
                "-O2", "-DNDEBUG", "-Wall", "-Wextra", "-Werror",
                "-I", root, source, "-o", binary,
            ], check=True)
            for seed in (1, 17, 20261212):
                with self.subTest(seed=seed):
                    subprocess.run([binary, str(seed)], check=True, timeout=10)
