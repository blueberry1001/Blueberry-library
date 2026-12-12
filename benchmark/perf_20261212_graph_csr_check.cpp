#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <tuple>
#include <utility>
#include <vector>
#include "blueberry/graph/dijkstra.hpp"

using namespace std;
template<class T> using Edges = vector<tuple<int, int, T>>;
uint64_t seed;
size_t cases, edges, sources, failures;
mt19937_64 rng;

void check(bool ok, const char* what) {
  if (!ok) {
    cerr << "FAIL " << what << " seed=" << seed << " case=" << cases << " sources=" << sources << '\n';
    exit(1);
  }
}

template<class T>
void layout(const auto& g, int n, const Edges<T>& input) {
  check(g.size() == n, "size");
  vector<size_t> pos(n);
  for (const auto& [u, v, w] : input) {
    auto row = g[u];
    check(pos[u] < row.size(), "missing edge");
    const auto& e = row[pos[u]++];
    check(e.to == v && e.cost == w, "unstable edge");
  }
  for (int u = 0; u < n; ++u) check(pos[u] == g[u].size(), "extra edge");
}

template<class T>
void compare(int n, const Edges<T>& input, T inf = numeric_limits<T>::max()) {
  ++cases;
  edges += input.size();
  auto copy = input;
  csr_base::WeightedCsrGraph<T> before(n, input);
  blueberry::WeightedCsrGraph<T> g(n, copy);
  check(copy == input, "modified input");
  Edges<T>().swap(copy);
  layout(before, n, input);
  layout(g, n, input);
  if (!n) return;
  for (int s : {0, n - 1, int(rng() % n)}) {
    ++sources;
    auto a = csr_base::dijkstra(before, s, inf);
    auto b = blueberry::dijkstra(g, s, inf);
    check(a.distance == b.distance && a.parent == b.parent && a.infinity == b.infinity, "all paths");
    int t = rng() % n;
    check(a.path_to(t) == b.path_to(t), "path_to");
    check(csr_base::dijkstra_path(before, s, t, inf) == blueberry::dijkstra_path(g, s, t, inf), "single path");
  }
}

struct Fault {};
struct Probe {
  int value;
  static inline int budget = -1, live = 0;
  static void hit() {
    if (!budget) throw Fault{};
    if (budget > 0) --budget;
  }
  Probe(int v = 0) : value(v) { ++live; }
  Probe(const Probe& p) : value(p.value) { hit(); ++live; }
  Probe& operator=(const Probe& p) { hit(); value = p.value; return *this; }
  ~Probe() { --live; }
  bool operator==(const Probe&) const = default;
};

template<class Graph>
int ownership() {
  Edges<Probe> input{{8, 0, 1}, {0, 8, 2}, {8, 0, 3}, {5, 5, 4}, {0, 0, 5}, {8, 8, 6}};
  const auto original = input;
  const Edges<Probe> old{{1, 0, -1}, {1, 1, -2}};
  Graph dest(2, old);
  int faults = 0;
  for (int i = 0; ; ++i) {
    int live = Probe::live;
    Probe::budget = i;
    try {
      Graph g(9, input);
      layout(g, 9, original);
      break;
    } catch (Fault&) {
      ++faults;
      check(Probe::live == live && input == original, "constructor unwind");
    }
  }
  Probe::budget = -1;
  Graph g(9, input);
  Graph tmp(g);
  Graph moved(std::move(tmp));
  for (int i = 0; i < 9; ++i)
    if (!g[i].empty()) check(g[i].data() != moved[i].data(), "shared storage");
  tmp = std::move(g);
  g = std::move(tmp);
  layout(g, 9, original);
  for (int i = 0; ; ++i) {
    int live = Probe::live;
    Probe::budget = i;
    try {
      check(&(dest = moved) == &dest, "copy result");
      break;
    } catch (Fault&) {
      ++faults;
      check(Probe::live == live && input == original, "copy unwind");
      layout(dest, 2, old);
      layout(moved, 9, original);
    }
  }
  Probe::budget = -1;
  moved = Graph();
  layout(dest, 9, original);
  return faults;
}

int main(int argc, char** argv) {
  seed = argc > 1 ? strtoull(argv[1], nullptr, 0) : 20261212;
  rng.seed(seed);
  int expected = ownership<csr_base::WeightedCsrGraph<Probe>>();
  check(!Probe::live, "baseline leak");
  failures = ownership<blueberry::WeightedCsrGraph<Probe>>();
  check(!Probe::live && expected > 0 && failures == size_t(expected), "lifetime or exception mismatch");
  compare<long long>(0, {});
  for (int m = 0, count = 1; m <= 6; ++m, count *= 3) {
    for (int code = 0; code < count; ++code) {
      Edges<long long> input;
      int x = code;
      for (int i = 0; i < m; ++i, x /= 3) input.emplace_back(x % 3, i % 2, m - i);
      compare(3, input);
    }
  }
  compare<double>(257, {{256, 0, 0.5}, {1, 3, 0}, {256, 1, 0.5}, {0, 3, 0}, {1, 1, 1.25}});
  compare<uint64_t>(65537, {{65536, 1, UINT64_MAX - 2}, {1, 0, 7}, {65536, 1, 0}, {0, 0, 0}});
  compare<long long>(65537, {});
  for (int n : {1, 2, 31, 255, 256, 257, 1024}) for (int trial = 0; trial < 24; ++trial) {
    Edges<long long> input;
    int m = trial == 0 ? 65537 : int(rng() % (5 * n + 1));
    for (int i = 0; i < m; ++i) {
      int u = rng() % n, v = rng() % n;
      if (trial % 4 == 0) u = n - 1;
      if (trial % 4 == 1) u = i % 2 ? 0 : n - 1;
      if (trial % 4 == 2) u /= 3;
      input.emplace_back(u, v, trial == 0 ? m - i : int(rng() % 4));
    }
    compare(n, input, trial % 2 ? 7LL : numeric_limits<long long>::max());
  }
  cout << "PASS seed=" << seed << " cases=" << cases << " edges=" << edges
       << " sources=" << sources << " faults=" << failures << '\n';
}
