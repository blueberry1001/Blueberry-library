import csv
import statistics
import subprocess
import sys

fields = ("cc case rev mode trial n m answer path_size hash sort_ns emit_ns build_ns "
          "emit_build_ns prepared_ns solve_ns answer_ns release_ns total_ns wall_ns peak_kib").split()


def run(gcc_base, gcc_head, clang_base, clang_head):
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(fields)
    programs = {"gcc": [gcc_base, gcc_head], "clang": [clang_base, clang_head]}
    modes = [(rev, mode) for mode in ("csr", "list", "direct") for rev in (0, 1)]
    for case in ("small", "random", "ties", "ordered"):
        reference = None
        for i in range(-1, 12):
            for cc in sorted(programs, reverse=bool(i % 2)):
                k = i % len(modes)
                order = modes[k:] + modes[:k]
                if i >= len(modes):
                    order.reverse()
                for rev, mode in order:
                    cmd = [programs[cc][rev], case, mode]
                    row = subprocess.check_output(cmd, text=True).strip().split(",")
                    if len(row) + 5 != len(fields):
                        raise ValueError(row)
                    if reference is None:
                        reference = row[:5]
                    if reference != row[:5] or (case == "ordered" and int(row[2]) != 999995000):
                        raise ValueError((cmd, reference, row))
                    if i >= 0:
                        out.writerow([cc, case, ("base", "head")[rev], mode, i + 1, *row])
            sys.stdout.flush()


def summary(path):
    groups = {}
    with open(path) as f:
        for row in csv.DictReader(f):
            key = tuple(row[k] for k in fields[:4])
            groups.setdefault(key, []).append(row)
    out = csv.writer(sys.stdout, lineterminator="\n")
    metrics = fields[10:]
    out.writerow([*fields[:4], *[m.replace("_ns", "_ms") for m in metrics],
                  "build_p25_ms", "build_p75_ms", "total_p25_ms", "total_p75_ms"])
    for key, rows in sorted(groups.items()):
        if sorted(int(r["trial"]) for r in rows) != list(range(1, 13)):
            raise ValueError(key)
        def values(metric):
            return [int(r[metric]) for r in rows if r[metric]]
        def median(metric):
            v = values(metric)
            if not v:
                return ""
            unit = 1e6 if metric.endswith("_ns") else 1
            return round(statistics.median(v) / unit, 6)
        def spread(metric):
            v = values(metric)
            if not v:
                return ["", ""]
            q = statistics.quantiles(v, n=4, method="inclusive")
            return [round(q[i] / 1e6, 6) for i in (0, 2)]
        out.writerow([*key, *map(median, metrics), *spread("build_ns"), *spread("total_ns")])


if len(sys.argv) == 2:
    summary(sys.argv[1])
else:
    run(*sys.argv[1:])
