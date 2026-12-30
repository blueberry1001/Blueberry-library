"""Linux comparison of the two factorial convolutions, using a CPU chosen via taskset.

Without --official-root, CPU and wall measure all calls, excluding setup and
checks. With --official-root, use unmodified verify drivers on hash-checked
fixtures. CPU and wall then include the executable and its standard I/O.
In both modes RSS is the process high-water mark in KiB.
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


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def cases(op, cfg):
    if cfg.official_root:
        category = "polynomial" if op == "taylor-shift" else "enumerative_combinatorics"
        name = (cfg.base / "verify/math" / (op + ".test.cpp")).read_text().splitlines()[0].split("/")[-1].strip('"')
        data = cfg.official_root / category / name
        hashes = json.loads((data / "hash.json").read_text())
        for key in sorted(k for k in hashes if k.endswith(".in")):
            shape = Path(key).stem
            src, ref = data / "in" / key, data / "out" / (shape + ".out")
            for path in (src, ref):
                if digest(path) != hashes[path.name]:
                    raise ValueError(path)
            with src.open() as f:
                n = int(f.readline().split()[0])
            yield n, shape, 1, (src, ref, data / "checker")
        return
    if cfg.limit:
        yield 4194304 if op == "taylor-shift" else 4194303, "dense", 1, None
        return
    for n in (0, 1, 2, 8, 32, 59, 60, 61, 62, 63, 64, 65, 127, 128, 129, 255, 256, 257,
              1024, 2048, 4097, 10007, 65536, 262143, 262144, 262145, 333333, 499999, 500000):
        yield n, "dense", max(1, 32768 // max(n, 1)), None
    if op == "taylor-shift":
        yield 524288, "dense", 1, None
        for shape in ("zero_c", "zero", "sparse", "trailing", "max"):
            yield 65536, shape, 1, None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("base", "head", "acl"):
        parser.add_argument(key, type=Path)
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--runs", type=int, default=5)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--official-root", type=Path)
    modes.add_argument("--limit", action="store_true")
    cfg = parser.parse_args()
    if cfg.runs < 1:
        parser.error("--runs must be positive")
    roots = {"base": cfg.base.resolve(), "head": cfg.head.resolve()}
    fields = ["median", "min", "max", *(f"run{i+1}" for i in range(cfg.runs))]
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["op", "n", "input", "calls", "version", "checksum",
                  *(f"{metric}_{f}" for metric in ("cpu_ms", "wall_ms", "rss_kib") for f in fields)])
    with tempfile.TemporaryDirectory() as tmp:
        dest = Path(tmp)
        flags = [cfg.compiler, "-std=gnu++20", "-O2", "-pipe", "-Wall", "-Wextra", "-Wshadow",
                 "-isystem", cfg.acl]
        for tag, root in roots.items():
            sp.run([*flags, "-DNDEBUG", "-I", root, Path(__file__).with_suffix(".cpp"),
                    "-o", dest / tag], check=True)
        for op in ("stirling-second", "taylor-shift"):
            if cfg.official_root:
                driver = Path("verify/math") / (op + ".test.cpp")
                if (cfg.base / driver).read_bytes() != (cfg.head / driver).read_bytes():
                    raise ValueError(driver)
                for tag, root in roots.items():
                    sp.run([*flags, "-D_GLIBCXX_ASSERTIONS", "-I", root, root / driver,
                            "-o", dest / (tag + "-driver")], check=True)
            for index, (n, shape, calls, fixture) in enumerate(cases(op, cfg)):
                samples = {tag: [] for tag in roots}
                hashes = set()
                for trial in range(-1, cfg.runs):
                    for tag in (reversed(roots) if (index + trial) % 2 else roots):
                        if fixture:
                            src, ref, checker = fixture
                            result = dest / "actual"
                            with src.open("rb") as inp, result.open("wb") as stream:
                                run = sp.run([dest / "base", dest / (tag + "-driver")], stdin=inp,
                                             stdout=stream, stderr=sp.PIPE, check=True, timeout=60)
                            cpu, wall, mem = run.stderr.split()
                            sp.run([checker, src, result, ref], check=True, stdout=sp.DEVNULL)
                            checksum = digest(result)
                        else:
                            args = [dest / tag, op, str(n), shape, str(calls)]
                            checksum, cpu, wall, mem = sp.check_output(args, text=True, timeout=60).split()
                        hashes.add(checksum)
                        if len(hashes) != 1:
                            raise ValueError((op, n, shape, trial, tag))
                        if trial >= 0:
                            samples[tag].append((float(cpu), float(wall), int(mem)))
                for tag, runs in samples.items():
                    record = [op, n, shape, calls, tag, checksum]
                    for values in zip(*runs):
                        record += [statistics.median(values), min(values), max(values), *values]
                    out.writerow(record)
                sys.stdout.flush()


if __name__ == "__main__":
    main()
