"""Compare Combinations on Linux. Supply BASE HEAD ACL, pin via taskset.

Synthetic inputs use random inclusive limits in [lo, hi] and round-robin
queries across all tables. Hash every factorial and inverse factorial after
timing. --official-root selects the existing driver and generated fixtures.
--grid checks the grid-path application against a DP and times four examples.
Official timings include program startup and standard I/O, excluding checker.
"""
import argparse
import csv
import hashlib
import json
import statistics
import subprocess as sp
import sys
import tempfile
from pathlib import Path


def cases():
    for mod in (998244353, 1000000009):
        for lo, hi, count in ((0, 0, 16384), (1, 1, 16384), (2, 8, 16384), (9, 32, 8192),
                              (33, 128, 4096), (129, 512, 2048), (513, 4096, 256),
                              (4097, 65536, 16), (65537, 200000, 4)):
            yield lo, hi, mod, count, 200000, "valid"
        for n in (200000, 200001, 999999, 1000000, 9999999, 10000000):
            yield n, n, mod, 1, min(n, 1000000), "valid"
        for shape in ("permutation", "boundary", "uniform"):
            yield 200000, 200000, mod, 1, 1000000, shape
    for n in (200000, 9999999):
        yield n, n, 1000000007, 1, 1000000, "valid"
    for mod in (2, 3, 7, 97):
        yield mod-1, mod-1, mod, 8192, 1000000, "uniform"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def fixtures(directory):
    hashes = json.loads((directory / "hash.json").read_text())
    inputs = sorted(Path(k).stem for k in hashes if k.endswith(".in"))
    if not inputs:
        raise ValueError("empty fixture set")
    for name in inputs:
        for suffix in ("in", "out"):
            path = directory / suffix / (name + "." + suffix)
            if digest(path) != hashes[path.name]:
                raise ValueError(path)
        with (directory / "in" / (name + ".in")).open() as stream:
            queries, mod = map(int, stream.readline().split())
            n = max(int(line.split()[0]) for line in stream)
        yield n, n, mod, 1, queries, name


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("base", "head", "acl"):
        parser.add_argument(key, type=Path)
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--runs", type=int, default=5)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--official-root", type=Path)
    mode.add_argument("--grid", action="store_true")
    cfg = parser.parse_args()
    if cfg.runs < 1:
        parser.error("--runs must be positive")
    roots = {"base": cfg.base.resolve(), "head": cfg.head.resolve()}
    metrics = (["cpu_ms", "wall_ms", "rss_kib"] if cfg.official_root else
               ["build_cpu_ms", "query_cpu_ms", "build_wall_ms", "query_wall_ms"])
    columns = ["lo", "hi", "mod", "tables", "queries", "input"]
    if cfg.grid:
        columns = ["H", "W", "A", "B", "calls", "expected"]
        metrics = ["cpu_ms", "wall_ms"]
    fields = ["median", "min", "max", *(f"run{i+1}" for i in range(cfg.runs))]
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow([*columns, "version", "checksum",
                  *(f"{metric}_{f}" for metric in metrics for f in fields)])
    flags = [cfg.compiler, "-std=gnu++20", "-O2", "-pipe", "-Wall", "-Wextra", "-Wshadow",
             "-isystem", cfg.acl.resolve()]
    with tempfile.TemporaryDirectory() as tmp:
        dest = Path(tmp)
        source = Path(__file__).with_suffix(".cpp")
        inputs = cases()
        if cfg.grid:
            source = source.with_name(source.stem + "_grid.cpp")
            inputs = [(2, 3, 1, 1, 8192, 2), (10, 7, 3, 4, 8192, 3570),
                      (100000, 100000, 99999, 99999, 8, 1),
                      (100000, 100000, 44444, 55555, 8, 738162020)]
        if cfg.official_root:
            directory = cfg.official_root / "enumerative_combinatorics/binomial_coefficient_prime_mod"
            inputs = fixtures(directory)
            driver = Path("verify/math/binomial-coefficient-prime-mod.test.cpp")
            if (cfg.base / driver).read_bytes() != (cfg.head / driver).read_bytes():
                raise ValueError(driver)
            sp.run([*flags, "-DNDEBUG", "-I", cfg.head, source, "-o", dest / "timer"], check=True)
        for tag, root in roots.items():
            mode, src = ("-D_GLIBCXX_ASSERTIONS", root / driver) if cfg.official_root else ("-DNDEBUG", source)
            sp.run([*flags, mode, "-I", root, src, "-o", dest / tag], check=True)
            if cfg.grid:
                sp.run([dest / tag], check=True, timeout=60)
        for index, case in enumerate(inputs):
            samples = {tag: [] for tag in roots}
            hashes = set()
            for trial in range(-1, cfg.runs):
                for tag in (reversed(roots) if (index + trial) % 2 else roots):
                    if cfg.official_root:
                        src = directory / "in" / (case[-1] + ".in")
                        ref = directory / "out" / (case[-1] + ".out")
                        result = dest / "actual"
                        with src.open("rb") as inp, result.open("wb") as stream:
                            run = sp.run([dest / "timer", dest / tag], stdin=inp, stdout=stream,
                                         stderr=sp.PIPE, check=True, timeout=60)
                        cpu, wall, rss = run.stderr.split()
                        sample = float(cpu), float(wall), int(rss)
                        sp.run([directory / "checker", src, result, ref], check=True, stdout=sp.DEVNULL)
                        checksum = digest(result)
                    else:
                        args = [dest / tag, *map(str, case)]
                        checksum, *values = sp.check_output(args, text=True, timeout=60).split()
                        sample = tuple(map(float, values))
                    hashes.add(checksum)
                    if len(hashes) != 1:
                        raise ValueError((case, trial, tag))
                    if trial >= 0:
                        samples[tag].append(sample)
            for tag, runs in samples.items():
                record = [*case, tag, checksum]
                for values in zip(*runs):
                    record += [statistics.median(values), min(values), max(values), *values]
                out.writerow(record)
            sys.stdout.flush()


if __name__ == "__main__":
    main()
