"""Compare Matrix::inv on Linux. Supply BASE HEAD ACL, pin the launcher via taskset.

For synthetic data, calls is the number of independently generated matrices.
A variable-size batch draws n between lo and hi inclusive. Mixed batches cycle
dense, unit upper triangular, weighted cyclic permutation, sparse, repeated
row and diagonal matrices. Timings exclude input generation and output hashing.
With --official-root use the original verify driver and generated fixtures.
Timing then includes process startup and standard I/O but excludes the checker.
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
    for n in (0, 1, 2, 4, 8, 16, 31, 32, 33, 48, 63, 64, 65, 96, 127, 128, 129, 192, 256, 384, 500):
        yield n, n, "dense", min(16384, max(1, 3000000 // max(1, n ** 3)))
    for shape in ("diagonal", "identity", "upper", "lower", "weighted_cycle",
                  "sparse", "duplicate", "lowrank", "zero"):
        for n in (16, 64, 256):
            sparse = shape in ("diagonal", "identity", "weighted_cycle", "zero")
            yield n, n, shape, max(1, min(4096, 524288 // (n*n) if sparse else 3000000 // (n**3)))
    for shape in ("dense", "mixed"):
        for lo, hi, calls in ((1, 8, 8190), (9, 32, 1020), (33, 96, 60), (97, 256, 6)):
            yield lo, hi, shape, calls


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
            n = int(stream.readline())
        yield n, n, name, 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("base", "head", "acl"):
        parser.add_argument(key, type=Path)
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--official-root", type=Path)
    cfg = parser.parse_args()
    if cfg.runs < 1:
        parser.error("--runs must be positive")
    roots = {"base": cfg.base.resolve(), "head": cfg.head.resolve()}
    metrics = ["cpu_ms", "wall_ms"]
    if cfg.official_root:
        metrics.append("rss_kib")
    fields = ["median", "min", "max", *(f"run{i+1}" for i in range(cfg.runs))]
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["lo", "hi", "input", "calls", "version", "checksum",
                  *(f"{metric}_{f}" for metric in metrics for f in fields)])
    flags = [cfg.compiler, "-std=gnu++20", "-O2", "-pipe", "-Wall", "-Wextra", "-Wshadow",
             "-isystem", cfg.acl.resolve()]
    with tempfile.TemporaryDirectory() as tmp:
        dest = Path(tmp)
        source = Path(__file__).with_suffix(".cpp")
        inputs = cases()
        if cfg.official_root:
            directory = cfg.official_root / "linear_algebra/inverse_matrix"
            inputs = fixtures(directory)
            driver = Path("verify/math/inverse-matrix.test.cpp")
            if (cfg.base / driver).read_bytes() != (cfg.head / driver).read_bytes():
                raise ValueError(driver)
            sp.run([*flags, "-DNDEBUG", "-I", cfg.head, source, "-o", dest / "timer"], check=True)
        for tag, root in roots.items():
            mode, src = ("-D_GLIBCXX_ASSERTIONS", root / driver) if cfg.official_root else ("-DNDEBUG", source)
            sp.run([*flags, mode, "-I", root, src, "-o", dest / tag], check=True)
        for index, case in enumerate(inputs):
            samples = {tag: [] for tag in roots}
            hashes = set()
            for trial in range(-1, cfg.runs):
                for tag in (reversed(roots) if (index + trial) % 2 else roots):
                    if cfg.official_root:
                        src = directory / "in" / (case[2] + ".in")
                        ref = directory / "out" / (case[2] + ".out")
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
                        checksum, cpu, wall = sp.check_output(args, text=True, timeout=60).split()
                        sample = float(cpu), float(wall)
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
