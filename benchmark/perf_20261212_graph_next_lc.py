"""Compare complete verification drivers with generated Library Checker tests on Linux."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

base, problems = map(Path, sys.argv[1:])
tests = {
    "bipartite-matching": ["max_random_00", "many_paths_00", "unique_matching_00", "augmented_cycle_02",
                           "cycle_00", "kuhn_killer_00"],
    "two-edge-connected-components": ["max_random_00", "large_cycle_00", "random_1_00"],
    "clique-enumeration": ["max_complete_00", "max_random_00", "star_00"],
    "triangle-enumeration": ["max_complete_00", "max_random_00", "star_00"],
}
writer = csv.writer(sys.stdout, lineterminator="\n")
writer.writerow("driver,case,repeat,order,revision,cpu_us,wall_us,rss_kib,sha256".split(","))


def measure(executable, source, output):
    with source.open("rb") as src, output.open("wb") as dst:
        start = time.monotonic_ns()
        child = subprocess.Popen([executable], stdin=src, stdout=dst)
        _, status, usage = os.wait4(child.pid, 0)
        child.returncode = os.waitstatus_to_exitcode(status)
        wall = time.monotonic_ns() - start
        if child.returncode != 0:
            raise RuntimeError(f"{executable} failed on {source}")
    return round((usage.ru_utime + usage.ru_stime) * 1e6), round(wall / 1000), usage.ru_maxrss


with tempfile.TemporaryDirectory() as work:
    output = Path(work) / "output"
    for driver, names in tests.items():
        src = Path("verify/graph") / (driver + ".test.cpp")
        problem = problems / "graph" / src.read_text().splitlines()[0].split("/")[-1].rstrip('"')
        for label, include in (("A", base), ("B", Path("."))):
            subprocess.run(["g++", "-std=gnu++20", "-O2", "-DNDEBUG", "-I" + str(include), "-I.",
                            "-I.deps/ac-library", src, "-o", Path(work) / label], check=True)
        for name in names:
            inp = problem / "in" / (name + ".in")
            expected = problem / "out" / (name + ".out")
            reference = None
            for i in range(-1, 6):
                order = "BA" if i >= 0 and i % 2 else "AB"
                for label in order:
                    stats = measure(Path(work) / label, inp, output)
                    digest = hashlib.sha256(output.read_bytes()).hexdigest()
                    if reference is None:
                        subprocess.run([problem / "checker", inp, output, expected], check=True, capture_output=True)
                        reference = digest
                    if digest != reference:
                        raise ValueError(f"different answer from {label} for {driver}/{name}")
                    if i >= 0:
                        writer.writerow([driver, name, i, order, label, *stats, digest])
            sys.stdout.flush()
