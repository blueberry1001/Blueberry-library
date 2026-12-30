"""Run the recurrence and Walk comparisons on Linux using taskset on the launcher.

Walk compares three solvers on the new tree. The other modes compile both
BASE and HEAD and use the 998244353 API supported in both versions.
All trials include hashing the answers, except for the official replay,
which times the unchanged verifier with standard I/O but not the checker.
"""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import statistics
import subprocess as sp
import sys
import tempfile
import time


def walk():
    for n in (1, 2, 5, 8, 12, 16, 25, 32, 50):
        for k in (1, 2*n - 1, 2*n, 10**18):
            if n == 1 and k == 1:
                continue
            for shape in ("random", "sparse"):
                yield n, k, shape, min(1024, max(4, (60000 if k == 1 else 6000) // (n*n)))
    for shape in ("zero", "cycle", "dense", "dag"):
        yield 50, 10**18, shape, 8
    for k in (101, 128, 1000, 1000000007, 1 << 59):
        yield 50, k, "random", 8


def recurrence():
    for d in (1, 8, 16, 31, 32, 40, 48, 50, 51, 52, 53, 56, 59, 60, 61, 63, 64, 65, 128, 1024, 4096):
        for k in (d+1, 10**18):
            yield d, k, "random", min(3000, max(1, (600000 if k < 10000 else 90000) // (d*d+10)))
    for d in (8, 50, 52, 59, 60, 1024):
        for shape in ("sparse", "zero"):
            yield d, (1 << 64)-1, shape, max(1, 60000 // (d*d))
    yield 100000, 100001, "random", 1
    yield 100000, 10**18, "random", 1


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def fixtures(root):
    hashes = json.loads((root / "hash.json").read_text())
    inputs = sorted(Path(key).stem for key in hashes if key.endswith(".in"))
    if not inputs:
        raise ValueError("no inputs")
    for name in inputs:
        for ext in ("in", "out"):
            path = root / ext / f"{name}.{ext}"
            if digest(path) != hashes[path.name]:
                raise ValueError(path)
        with (root / "in" / f"{name}.in").open() as f:
            d, k = map(int, f.readline().split())
        yield d, k, name, 1


def replay(exe, root, name, out):
    src = root / "in" / f"{name}.in"
    ref = root / "out" / f"{name}.out"
    with src.open("rb") as inp, out.open("wb") as dest:
        start = time.perf_counter_ns()
        pid = os.fork()
        if not pid:
            try:
                os.dup2(inp.fileno(), 0)
                os.dup2(dest.fileno(), 1)
                os.execl(exe, str(exe))
            finally:
                os._exit(127)
        _, status, usage = os.wait4(pid, 0)
        elapsed = time.perf_counter_ns() - start
        if status:
            raise RuntimeError((exe, name, status))
    sp.run([root / "checker", src, out, ref], check=True, stdout=sp.DEVNULL)
    return digest(out), ((usage.ru_utime + usage.ru_stime)*1000, elapsed/1e6)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("base", "head", "acl"):
        parser.add_argument(key, type=Path)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--walk", action="store_true")
    group.add_argument("--official-root", type=Path)
    parser.add_argument("--focus", action="store_true",
                        help="repeat selected random degrees or only the small official cases")
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--runs", type=int, default=7)
    cfg = parser.parse_args()
    if cfg.runs < 1:
        parser.error("--runs must be positive")
    if cfg.walk and cfg.focus:
        parser.error("--focus only applies to recurrence queries")
    flags = [cfg.compiler, "-std=gnu++20", "-O2", "-pipe", "-Wall", "-Wextra", "-Wshadow",
             "-isystem", cfg.acl, "-D_GLIBCXX_ASSERTIONS" if cfg.official_root else "-DNDEBUG"]
    fields = ["median", "min", "max", *(f"run{i+1}" for i in range(cfg.runs))]
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["n" if cfg.walk else "d", "k", "input", "calls", "version", "checksum",
                  *(f"{metric}_{s}" for metric in ("cpu_ms", "wall_ms") for s in fields)])
    with tempfile.TemporaryDirectory() as tmp:
        dest = Path(tmp)
        source = Path(__file__).with_suffix(".cpp")
        if cfg.walk:
            exe = dest / "walk"
            sp.run([*flags, "-I", cfg.head, source, "-o", exe], check=True)
            cmds = {v: exe for v in ("rec", "pow16", "pow8")}
            cases = walk()
        else:
            cmds = {}
            cases = recurrence()
            if cfg.official_root:
                root = cfg.official_root / "other/kth_term_of_linearly_recurrent_sequence"
                cases = fixtures(root)
                driver = Path("verify/math/kth-term-of-linearly-recurrent-sequence.test.cpp")
                if (cfg.head / driver).read_bytes() != (cfg.base / driver).read_bytes():
                    raise ValueError(driver)
            for tag, tree in (("base", cfg.base), ("head", cfg.head)):
                src = tree / driver if cfg.official_root else source.with_name(source.stem + "_kth.cpp")
                sp.run([*flags, "-I", tree, src, "-o", dest / tag], check=True)
                cmds[tag] = dest / tag
        if cfg.focus:
            if cfg.official_root:
                cases = (case for case in cases if case[2].startswith("small_"))
            else:
                cases = (case for case in cases
                         if case[0] in (51, 52, 59, 60, 64, 100000) and case[2] == "random")
        for index, case in enumerate(cases):
            samples = {v: [] for v in cmds}
            hashes = set()
            order = list(cmds)
            for trial in range(-1, cfg.runs):
                at = (trial + index) % len(order)
                for v in order[at:] + order[:at]:
                    if cfg.official_root:
                        h, values = replay(cmds[v], root, case[2], dest / "answer")
                    else:
                        args = [cmds[v], *map(str, case)]
                        if cfg.walk:
                            args.append(v)
                        h, cpu, wall = sp.check_output(args, text=True, timeout=60).split()
                        values = float(cpu), float(wall)
                    hashes.add(h)
                    if len(hashes) != 1:
                        raise ValueError((case, trial, v, hashes))
                    if trial >= 0:
                        samples[v].append(values)
            for tag, runs in samples.items():
                record = [*case, tag, h]
                for values in zip(*runs):
                    record += [statistics.median(values), min(values), max(values), *values]
                out.writerow(record)
            sys.stdout.flush()


if __name__ == "__main__":
    main()
