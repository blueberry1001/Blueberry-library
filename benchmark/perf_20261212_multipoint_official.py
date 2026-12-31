"""Linux replay for the three verify/math drivers with generated Library Checker fixtures.

Run with BASE_ROOT HEAD_ROOT ACL_ROOT PROBLEMS_ROOT. Pin the launcher with taskset.
The timer covers fork through wait4. It excludes file opens, hashes and the checker.
"""
import argparse
import csv
import hashlib
import json
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    args = argparse.ArgumentParser(description=__doc__)
    for name in ("base", "head", "acl", "problems"):
        args.add_argument(name, type=Path)
    ops = ["multipoint-evaluation", "polynomial-interpolation", "polynomial-product"]
    args.add_argument("--ops", choices=ops, nargs="+", default=ops)
    args.add_argument("--cases", nargs="+")
    args.add_argument("--runs", type=int, default=3)
    cfg = args.parse_args()
    if cfg.runs < 1:
        args.error("--runs must be positive")
    log = csv.writer(sys.stdout, lineterminator="\n")
    fields = ["op", "case", "version", "median_ms", "min_ms", "max_ms", "median_maxrss_kib"]
    log.writerow(fields + [f"{label}{i+1}" for label in ("run", "mem") for i in range(cfg.runs)])
    variants = {"base": cfg.base.resolve(), "head": cfg.head.resolve()}
    flags = ["g++", "-std=gnu++20", "-O2", "-pipe", "-Wall", "-Wextra", "-Wshadow",
             "-D_GLIBCXX_ASSERTIONS", "-I", cfg.acl]
    with tempfile.TemporaryDirectory() as tmp:
        timer, output = Path(tmp) / "time", Path(tmp) / "actual"
        source = Path(__file__).with_name("perf_20261212_multipoint_timer.cpp")
        subprocess.run(["g++", "-std=gnu++20", "-O2", source, "-o", timer], check=True)
        index = 0
        for op in cfg.ops:
            driver = Path("verify/math") / (op + ".test.cpp")
            if (cfg.base / driver).read_bytes() != (cfg.head / driver).read_bytes():
                raise ValueError(f"verify driver changed: {op}")
            name = (cfg.base / driver).read_text().splitlines()[0].split("/")[-1].strip('"')
            data = cfg.problems / "polynomial" / name
            hashes = json.loads((data / "hash.json").read_text())
            cases = sorted(Path(key).stem for key in hashes if key.endswith(".in"))
            if not cases or (cfg.cases and not set(cfg.cases) <= set(cases)):
                raise ValueError(f"missing cases for {op}")
            for version, root in variants.items():
                subprocess.run([*flags, "-I", root, root / driver, "-o", Path(tmp) / version], check=True)
            for case in cases:
                if cfg.cases and case not in cfg.cases:
                    continue
                src, ref = data / "in" / (case + ".in"), data / "out" / (case + ".out")
                for path in (src, ref):
                    if digest(path) != hashes[path.name]:
                        raise ValueError(f"unexpected fixture: {path}")
                samples = {version: [] for version in variants}
                baseline = None
                for trial in range(-1, cfg.runs):
                    order = list(variants)
                    if trial >= 0 and (index + trial) % 2:
                        order.reverse()
                    for version in order:
                        with src.open("rb") as inp, output.open("wb") as out:
                            run = subprocess.run([timer, Path(tmp) / version], stdin=inp, stdout=out,
                                                 stderr=subprocess.PIPE, check=True, timeout=60)
                        elapsed, rss = run.stderr.split()
                        subprocess.run([data / "checker", src, output, ref], check=True, stdout=subprocess.DEVNULL)
                        if baseline is None:
                            baseline = digest(output)
                        elif digest(output) != baseline:
                            raise ValueError((op, case, version, trial))
                        if trial >= 0:
                            samples[version].append((float(elapsed), int(rss)))
                for version, values in samples.items():
                    times, memory = zip(*values)
                    log.writerow([op, case, version, statistics.median(times), min(times), max(times),
                                  statistics.median(memory), *times, *memory])
                index += 1
                sys.stdout.flush()


if __name__ == "__main__":
    main()
