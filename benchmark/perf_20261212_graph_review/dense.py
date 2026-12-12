"""Run this file from the PR 126 worktree on Linux, with CPU affinity set by taskset."""
import csv
import hashlib
import json
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile

src = 'benchmark/perf_20261212_graph_csr_input.cpp'
base, lc = map(Path, sys.argv[1:])
data = lc / 'in/max_dense_random_00.in'
if hashlib.sha256(data.read_bytes()).hexdigest() != json.loads((lc / 'hash.json').read_text())[data.name]:
    raise ValueError(data)
writer = csv.writer(sys.stdout, lineterminator='\n')
writer.writerow('compiler,repeat,order,checksum,base_cpu_ns,head_cpu_ns,base_wall_ns,head_wall_ns,base_kib,head_kib'.split(','))
cases = {k: [] for k in ('gcc', 'clang')}
first = None
with tempfile.TemporaryDirectory() as tmp:
    w = Path(tmp)
    for c, tag in [('g++', 'gcc'), ('clang++', 'clang')]:
        for label, inc in [('A', str(base)), ('B', '.')]:
            subprocess.run([c, '-O2', '-std=gnu++20', '-DNDEBUG', '-Wall', '-Wextra', '-Wshadow', '-Werror',
                            '-I' + inc, '-I.', '-isystem', '.deps/ac-library', src, '-o', w / (tag + label)], check=True)
    for i in range(-1, 64):
        order = 'AB' if i % 2 == 0 else 'BA'
        for c in sorted(cases, reverse=i % 4 >= 2):
            pair = {}
            for label in order:
                with data.open('rb') as inp:
                    row = subprocess.check_output([w / (c + label)], stdin=inp, text=True)
                checksum, cpu, wall, peak = map(int, row.split(','))
                if first is None:
                    first = checksum
                if first != checksum or min(cpu, wall, peak) <= 0:
                    raise ValueError((c, i, label))
                pair[label] = (cpu, wall, peak)
            if i >= 0:
                a, u, x = pair['A']
                b, v, y = pair['B']
                cases[c].append((a / 1e6, b / 1e6))
                writer.writerow([c, i, order, checksum, a, b, u, v, x, y])
        sys.stdout.flush()
for c, pts in cases.items():
    changes = [100 * (b/a - 1) for a, b in pts]
    print(c, *[statistics.median(x) for x in zip(*pts)], statistics.quantiles(changes, method='inclusive'), file=sys.stderr)
