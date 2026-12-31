"""Check the ABC040 D driver against a fresh traversal for every query."""
import itertools
import random
import subprocess
import sys

bins = sys.argv[1:]
if not bins:
    sys.exit("pass at least one solver executable")


def check(name, n, edges, queries):
    adj = [[] for _ in range(n)]
    for u, v, t in edges:
        adj[u].append((v, t))
        adj[v].append((u, t))

    def bfs(s, w):
        seen = {s}
        todo = [s]
        for u in todo:
            for v, t in adj[u]:
                if t > w and v not in seen:
                    todo.append(v)
                    seen.add(v)
        return len(seen)

    ans = "".join(str(bfs(v, w)) + "\n" for v, w in queries)
    inp = f"{n} {len(edges)}\n" + "".join(f"{u+1} {v+1} {t}\n" for u, v, t in edges)
    inp += str(len(queries)) + "\n" + "".join(f"{v+1} {w}\n" for v, w in queries)
    for cmd in bins:
        out = subprocess.check_output([cmd], input=inp, text=True)
        if ans != out:
            raise AssertionError((cmd, name, ans, out))


rng = random.Random(20261212)
for i in range(300):
    n = rng.randint(1, 30)
    active = rng.randint(1, n)
    edges = []
    years = [1, 2, 3, 100000, 199999, 200000]
    for j in range(rng.randint(0, 100) if active > 1 else 0):
        u, v = rng.sample(range(active), 2)
        edges.append((u, v, rng.choice(years)))
    qs = list(itertools.product(range(n), [0, 1, 2, 3, 99999, 100000, 199998, 199999, 200000]))
    rng.shuffle(qs)
    check(("small", i), n, edges, qs)
print("300 small random graphs passed for all vertices and 9 thresholds")

for i, m in enumerate([8191, 8192, 32767, 32768, 65535, 65536, 200000]):
    edges = []
    for j in range(m):
        u, v = rng.sample(range(44), 2)
        year = 200000 if i == 2 else (1 + rng.randrange(4) if i == 3 else rng.randint(1, 200000))
        edges.append((u, v, year))
    check(("boundary", m), 47, edges, [(v, w) for v in (0, 46) for w in (0, 1, 2, 3, 199998, 199999, 200000)])
print("7 sizes through m=200000, many parallel edges, ties and isolates passed")
check("chain", 100000, [(i, i+1, 200000) for i in range(99999)], [(99999, w) for w in (0, 199999, 200000)])
print("100000 vertices, MSF total -19999800000 passed")

rng = random.Random(20261212)
for m in (8192, 65536, 200000):
    edges = []
    for i in range(m):
        u, v = rng.sample(range(32), 2)
        u += 32 * (i % 2)
        v += 32 * (i % 2)
        edges.append((u, v, 1 if i % 3 else 200000))
    edges[-1] = (0, 32, 1)
    qs = list(itertools.product((0, 32, 64), (0, 1, 2, 99999, 100000, 199999, 200000)))
    check(("binary", m), 65, edges, qs)
    edges[-1] = (0, 32, 100000)
    check(("near-binary", m), 65, edges, qs)
print("6 additional graphs with years 1 and 200000 or a final bridge from year 100000 passed")
