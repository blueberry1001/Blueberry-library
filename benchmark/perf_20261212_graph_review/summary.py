"""Recalculate paired medians for the supplementary measurements."""
from collections import defaultdict
from pathlib import Path
import csv
from statistics import median, quantiles

root = Path(__file__).parent


def read(filename):
    with (root / filename).open() as f:
        return list(csv.DictReader(f))


def describe(series):
    m1, m2 = [median(x) for x in zip(*series)]
    lo, m, hi = quantiles([100 * (b / a - 1) for a, b in series], method="inclusive")
    return f"{m1:.4f} → {m2:.4f} | {m:+.1f} [{lo:+.1f}, {hi:+.1f}]"


def pairs(rows, repeats):
    if [int(r['repeat']) for r in rows] != list(range(repeats)):
        raise ValueError("missing or repeated rows")
    if any(r['order'] != ['AB', 'BA'][i % 2] or r['checksum'] != rows[0]['checksum'] for i, r in enumerate(rows)):
        raise ValueError("inconsistent checksums or execution order")
    return [(int(r['base_cpu_ns']) / 1e6, int(r['head_cpu_ns']) / 1e6) for r in rows]


stats = defaultdict(list)
for compiler in ("gcc", "clang"):
    for module, n in (("msf", 31), ("csr", 29)):
        groups = defaultdict(list)
        for r in read(f'{module}-lc-{compiler}.csv'):
            groups[r['case']].append(r)
        if len(groups) != n:
            raise ValueError(module)
        inputs = [pairs(rows, 8) for rows in groups.values()]
        total = [[sum(v) for v in zip(*series)] for series in zip(*inputs)]
        stats[f'{module} 合計'].append(describe(total))
    groups = defaultdict(list)
    for r in read(f'csr-input-{compiler}.csv'):
        groups[r['case']].append(r)
    for name, rows in groups.items():
        stats[name].append(describe(pairs(rows, 12)))
    for filename in ("dense.csv", "dense-repeat.csv"):
        selected = [r for r in read(filename) if r['compiler'] == compiler]
        stats[filename].append(describe(pairs(selected, 64)))
print('| 対象 | GCC ms | 変化 % | Clang ms | 変化 % |')
print('|---|---:|---:|---:|---:|')
for name, (gcc, clang) in stats.items():
    print(f'| {name} | {gcc} | {clang} |')
