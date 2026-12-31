"""Measure official inputs with Linux wait4 and compare each run's output."""
import csv
import os
from pathlib import Path
from statistics import median
import subprocess
import sys
import tempfile


CASES = {
    "heavy-light-decomposition-noncommutative": ("max_random_00", "worst_for_path_decomposition_00"),
    "heavy-light-decomposition-path": ("max_random_00", "line_00"),
    "heavy-light-decomposition-subtree": ("max_random_00",),
    "jump-on-tree": ("max_random_00", "line_00", "almost_line_00"),
    "linear-lca": ("max_random_00", "max_line_00"),
}


def measure(binary, source, expected):
    with source.open("rb") as input_file, tempfile.TemporaryFile() as output:
        with subprocess.Popen([binary], stdin=input_file, stdout=output) as process:
            _, status, usage = os.wait4(process.pid, 0)
            process.returncode = os.waitstatus_to_exitcode(status)
            output.seek(0)
            if process.returncode or output.read() != expected:
                raise RuntimeError((binary, source, process.returncode))
    return (usage.ru_utime + usage.ru_stime) * 1000, usage.ru_maxrss


def run(compiler, problems, roots, work):
    flags = ["-std=gnu++20", "-O2", "-pipe", "-Wall", "-Wextra", "-Wshadow",
             "-Werror", "-D_GLIBCXX_ASSERTIONS", "-isystem", ".deps/ac-library"]
    versions = list(roots)
    for target, cases in CASES.items():
        source = Path("verify/graph") / f"{target}.test.cpp"
        problem = source.read_text().split('"')[1].split("/")[-1]
        folder = problems / "tree" / problem
        for name, root in roots.items():
            subprocess.run([compiler, *flags, "-I" + str(root), source, "-o", work / name], check=True)
        for case in cases:
            expected = (folder / "out" / f"{case}.out").read_bytes()
            samples = {name: [] for name in versions}
            for repeat in range(6):
                for offset in range(len(versions)):
                    name = versions[(repeat + offset) % len(versions)]
                    usage = measure(work / name, folder / "in" / f"{case}.in", expected)
                    if repeat:
                        samples[name].append(usage)
            for name in versions:
                stats = [round(fn(values), 3) for values in zip(*samples[name]) for fn in (min, median, max)]
                yield [compiler, target, case, name, *stats]


if __name__ == "__main__":
    if len(sys.argv) != 6:
        raise SystemExit("Expected compiler, problem checkout, main, PR #101 and candidate include roots")
    if not hasattr(os, "wait4") or not sys.platform.startswith("linux"):
        raise SystemExit("This benchmark requires Linux wait4 for peak RSS in KiB")
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(["compiler", "target", "case", "version", "min_ms", "median_ms", "max_ms",
                     "min_rss_kib", "median_rss_kib", "max_rss_kib"])
    with tempfile.TemporaryDirectory() as directory:
        roots = dict(zip(("main", "pr101", "head"), sys.argv[3:]))
        writer.writerows(run(sys.argv[1], Path(sys.argv[2]), roots, Path(directory)))
