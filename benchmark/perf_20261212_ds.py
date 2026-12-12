"""Run the data structure microbenchmarks from repository root. See the adjacent report."""
import csv
from pathlib import Path
import statistics
import subprocess
import sys


def cases(name):
    if name == "wavelet":
        for n, q, copies in [(65, 100, 500), (4096, 4000, 5), (200000, 20000, 1)]:
            for mode in "rand dense sorted skew equal two dup zigzag".split():
                yield (n, q, copies, mode)
    elif name == "beats":
        for n, q in [(31, 30000), (4096, 30000), (100000, 50000)]:
            for mode in "mix edge ordered short point add read".split():
                yield (n, q, mode)
    else:
        yield ()


def run(path, name, args):
    lines = subprocess.check_output([path, *map(str, args)], text=True).splitlines()
    for line in lines:
        row = line.replace(",", " ").split()
        if name == "wavelet":
            n, q, copies, mode = args
            for op, ms in zip(["build", "kth", "freq"], row[1:], strict=True):
                yield (op, n, q, mode), row[0], float(ms)
        elif name == "beats":
            n, q, mode = args
            for op, ms in zip(["build", "ops"], row[:2], strict=True):
                yield (op, n, q, mode), row[2], float(ms)
        elif name == "segment":
            typ, n, q, mode, check, build, ops = row
            yield (typ + "_build", n, q, mode), check, float(build)
            yield (typ, n, q, mode), check, float(ops)
        else:
            n, op, us, check = row
            q = 300000 if name == "fenwick" else max(int(n), 250000)
            yield (op, n, q, "-"), check, float(us) / 1000


def measure(name, base, head, repeats):
    times, checks = {}, {}
    for args in cases(name):
        for i in range(repeats + 1):
            for side in (i % 2, 1 - i % 2):
                for key, check, ms in run([base, head][side], name, args):
                    if checks.setdefault(key, check) != check:
                        raise ValueError(f"checksum mismatch: {key}")
                    if i:
                        times.setdefault(key, [[], []])[side].append(ms)
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["operation", "n", "q", "shape", "checksum", "base_ms", "head_ms"]
                 + [f"{v}_{i}" for v in ("base", "head") for i in range(1, repeats + 1)])
    for key, (a, b) in times.items():
        if len(a) != repeats or len(b) != repeats:
            raise ValueError(f"missing measurement: {key}")
        out.writerow([*key, checks[key], statistics.median(a), statistics.median(b), *a, *b])


if __name__ == "__main__":
    name, base, head, repeats = sys.argv[1:]
    measure(name, Path(base).resolve(), Path(head).resolve(), int(repeats))
