#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
#include "blueberry/graph/dijkstra.hpp"

#ifdef CSR_HEAP
#include <cstddef>
#include <cstdlib>
#include <new>

namespace {
struct alignas(std::max_align_t) Header { std::size_t bytes; };
bool tracking = false;
std::size_t live = 0, peak = 0;
}

void* operator new(std::size_t n) {
  if (n > SIZE_MAX - sizeof(Header)) throw std::bad_alloc();
  auto* p = static_cast<Header*>(std::malloc(sizeof(Header) + n));
  if (!p) throw std::bad_alloc();
  p->bytes = tracking ? n : 0;
  live += p->bytes;
  peak = std::max(peak, live);
  return p + 1;
}

[[gnu::noinline]] void operator delete(void* ptr) noexcept {
  if (!ptr) return;
  auto* p = static_cast<Header*>(ptr) - 1;
  live -= p->bytes;
  std::free(p);
}

void operator delete(void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
#endif

using namespace std;
using Edges = vector<tuple<int, int, long long>>;
using Graph = blueberry::WeightedCsrGraph<long long>;

uint64_t digest(const Graph& g) {
  uint64_t h = g.size();
  for (int u = 0; u < g.size(); ++u) {
    h = h * 1000003 + g[u].size();
    for (auto [v, w] : g[u]) h = (h * 1000003 + v) * 1000003 + w;
  }
  return h;
}

int main() {
#ifdef CSR_HEAP
  cout << "case,n,m,checksum,peak_bytes,retained_bytes,temporary_bytes\n";
#endif
  for (string name : {"tiny", "empty", "isolates", "random", "sparse", "line", "shuffled", "star",
                      "sink", "parallel", "grid", "dense", "half", "small", "skew"}) {
    int n = 250000, m = 500000;
    if (name == "tiny") n = 20, m = 80;
    if (name == "skew") n = 100000, m = 300000;
    if (name == "small") n = 1024, m = 4096;
    if (name == "sparse") n = 450000, m = 400000;
    if (name == "isolates") n = 500000, m = 5000;
    if (name == "empty") n = 500000, m = 0;
    if (name == "dense") n = 707, m = n * (n - 1);
    if (name == "line" || name == "shuffled" || name == "star" || name == "sink") n = 500000, m = n - 1;
    if (name == "grid") n = 350 * 350, m = 350 * 349 * 4;
    Edges e;
    e.reserve(m);
    mt19937 rng(20261212);
    auto add = [&](int a, int b) { e.emplace_back(a, b, rng() % 1000000001); };
    if (name == "grid") {
      for (int i = 0; i < n; ++i) {
        if (i % 350 != 349) { add(i, i + 1); add(i + 1, i); }
        if (i + 350 < n) { add(i, i + 350); add(i + 350, i); }
      }
    } else if (name == "dense") {
      for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) if (i != j) add(i, j);
    } else for (int i = 0; i < m; ++i) {
      if (name == "line" || name == "shuffled") add(i, i + 1);
      else if (name == "star") add(n - 1, i);
      else if (name == "sink") add(i, n - 1);
      else if (name == "parallel") add(0, 1);
      else {
        int size = name == "half" ? n / 2 : n;
        int u = rng() % size;
        if (name == "skew" && rng() % 20) u %= 8;
        add(u, rng() % size);
      }
    }
    if (name == "shuffled" || name == "dense") shuffle(e.begin(), e.end(), rng);
    if (int(e.size()) != m) throw runtime_error(name);
#ifdef CSR_HEAP
    if (live) throw runtime_error("unexpected live allocation");
    peak = 0;
    tracking = true;
    Graph g(n, e);
    tracking = false;
    auto retained = (size_t(n) + 1) * sizeof(size_t) + e.size() * sizeof(blueberry::WeightedEdge<long long>);
    if (live != retained || peak < live) throw runtime_error(name);
    cout << name << ',' << n << ',' << m << ',' << digest(g) << ','
         << peak << ',' << live << ',' << peak - live << '\n';
#else
    uint64_t h = digest(Graph(n, e));
    int batch = max(1, 240000 / (n + m));
    auto start = chrono::steady_clock::now();
    clock_t cpu = clock();
    uint64_t sampled = 0;
    for (int i = 0; i < batch; ++i) {
      Graph g(n, e);
      auto row = g[i % n];
      sampled += row.size() + (row.empty() ? 0 : row.front().cost);
    }
    auto ticks = clock() - cpu;
    auto ns = chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now() - start).count();
    cout << name << ',' << n << ',' << m << ',' << batch << ',' << (h ^ sampled) << ','
         << ticks * 1000000000LL / CLOCKS_PER_SEC << ',' << ns << '\n';
#endif
  }
}
