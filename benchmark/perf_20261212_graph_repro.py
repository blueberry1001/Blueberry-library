"""Measure one case per process. Raw CSV goes to stdout, summaries to stderr."""
import argparse
import csv
import hashlib
from pathlib import Path
from statistics import median, quantiles
import subprocess
import sys

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("base", type=Path)
parser.add_argument("head", type=Path)
parser.add_argument("line", type=Path, help="Library Checker shortest_path/in/line_00.in")
parser.add_argument("--pairs", type=int, default=24)
parser.add_argument("--smoke", action="store_true", help="two pairs of single calls")
args = parser.parse_args()
pairs = 2 if args.smoke else args.pairs
if pairs < 2 or pairs % 2:
    parser.error("choose a positive even number of pairs")
if args.base.samefile(args.head):
    parser.error("expected two distinct executables")
print("line_00 SHA-256", hashlib.sha256(args.line.read_bytes()).hexdigest(), file=sys.stderr)
cases = {"dijkstra-list-chain": 32, "dijkstra-list-line_00": 2, "trail-D-parallel": 32, "trail-D-roundtrip": 8}
writer = csv.writer(sys.stdout, lineterminator="\n")
writer.writerow("case,repeat,order,batch,checksum,base_cpu_ns,head_cpu_ns,base_wall_ns,head_wall_ns".split(","))


def summarize(timer, rows, batch):
    base, head = zip(*rows)
    ratios = [100 * (b / a - 1) for a, b in rows]
    q1, mid, q3 = quantiles(ratios, n=4, method="inclusive")
    slower = sum(x > 0 for x in ratios)
    ties = ratios.count(0)
    print(f"{timer} ms/call {median(base)/batch/1e6:.4f} -> {median(head)/batch/1e6:.4f}, "
          f"paired median {mid:+.2f}% [Q1 {q1:+.2f}%, Q3 {q3:+.2f}%], "
          f"AB {median(ratios[::2]):+.2f}%, BA {median(ratios[1::2]):+.2f}%, "
          f"slower {slower}/{pairs}, ties {ties}", file=sys.stderr)


for name, batch in cases.items():
    if args.smoke:
        batch = 1
    print(name, "batch", batch, file=sys.stderr)
    expected = None
    cpu, wall = [], []
    for i in range(pairs):
        order = "BA" if i % 2 else "AB"
        result = {}
        for label in order:
            exe = args.base if label == "A" else args.head
            command = [exe.resolve(), name, str(batch)]
            if name == "dijkstra-list-line_00":
                with args.line.open("rb") as data:
                    output = subprocess.check_output(command, stdin=data)
            else:
                output = subprocess.check_output(command)
            checksum, c, w = map(int, output.split())
            if expected is None:
                expected = checksum
            if checksum != expected or min(c, w) <= 0:
                raise ValueError((name, i, label, expected, output))
            result[label] = c, w
        cpu.append((result["A"][0], result["B"][0]))
        wall.append((result["A"][1], result["B"][1]))
        writer.writerow([name, i, order, batch, expected, *cpu[-1], *wall[-1]])
        sys.stdout.flush()
    summarize("cpu", cpu, batch)
    summarize("wall", wall, batch)
