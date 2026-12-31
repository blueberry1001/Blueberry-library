#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include "blueberry/graph/biconnected-components.hpp"
#include "blueberry/graph/complement-components.hpp"
#include "blueberry/graph/cycle-detection.hpp"
#include "blueberry/graph/dijkstra.hpp"
#include "blueberry/graph/eulerian-trail.hpp"

using namespace std;
using namespace blueberry;
using Edges = vector<pair<int, int>>;
using Clock = chrono::steady_clock;
mt19937 rng(20261212);

template<class F>
void measure(const string& name, int n, size_t m, F run) {
  int batch = n + m < 1024 ? 3000 : 1;
  uint64_t checksum = run();
  auto start = Clock::now();
  auto cpu = clock();
  for (int i = 0; i < batch; ++i) checksum += run();
  auto ticks = clock() - cpu;
  auto ns = chrono::duration_cast<chrono::nanoseconds>(Clock::now() - start).count();
  cout << name << ',' << n << ',' << m << ',' << batch << ',' << checksum << ','
       << ticks * 1000000000LL / CLOCKS_PER_SEC << ',' << ns << '\n';
}

uint64_t sample(const vector<int>& a) {
  return a.empty() ? 0 : a.size() * 1000003ULL + a.front() * 31ULL + a.back();
}
uint64_t sample(const vector<vector<int>>& a) {
  return a.empty() ? 0 : a.size() * 1000003ULL + sample(a.front()) * 31 + sample(a.back());
}

void cycles(const string& name, int n, const Edges& e) {
  measure("cycle-D-" + name, n, e.size(), [&] { return sample(find_cycle<true>(n, e)); });
  measure("cycle-U-" + name, n, e.size(), [&] { return sample(find_cycle<false>(n, e)); });
}
void trails(const string& name, int n, const Edges& e) {
  measure("trail-D-" + name, n, e.size(), [&] {
    EulerianTrail<true> t(n, e);
    return sample(t.vertices()) + sample(t.edges()) + t.exists();
  });
  measure("trail-U-" + name, n, e.size(), [&] {
    EulerianTrail<false> t(n, e);
    return sample(t.vertices()) + sample(t.edges()) + t.exists();
  });
}
void blocks(const string& name, int n, const Edges& e) {
  measure("blocks-" + name, n, e.size(), [&] { return sample(BiconnectedComponents(n, e).groups()); });
}
void complement(const string& name, int n, const Edges& e) {
  vector<vector<int>> g(n);
  for (auto [u, v] : e) { g[u].push_back(v); g[v].push_back(u); }
  measure("complement-" + name, n, e.size(), [&] { return sample(complement_components(g)); });
}
void shortest(const string& name, int n, const Edges& e, unsigned mod) {
  WeightedGraph<long long> g(n);
  vector<tuple<int, int, long long>> input;
  for (auto [u, v] : e) {
    long long w = rng() % mod;
    g[u].push_back({v, w});
    input.emplace_back(u, v, w);
  }
  WeightedCsrGraph<long long> csr(n, input);
  auto all = [&](const auto& graph) {
    auto r = dijkstra(graph, 0);
    return sample(r.parent) + r.distance.back();
  };
  measure("dijkstra-list-" + name, n, e.size(), [&] { return all(g); });
  measure("dijkstra-csr-" + name, n, e.size(), [&] { return all(csr); });
  measure("path-csr-" + name, n, e.size(), [&] {
    auto r = dijkstra_path(csr, 0, n - 1);
    return sample(r.second) + r.first;
  });
}

int main() {
  Edges e{{0,1}, {1,2}, {2,0}, {0,3}, {3,4}, {4,5}, {5,3}};
  cycles("tiny", 6, e);
  trails("tiny", 6, e);
  blocks("tiny", 6, e);
  complement("tiny", 6, e);
  shortest("tiny", 6, e, 100);
  const int n = 100000;
  e.clear();
  for (int v = 1; v < n; ++v) e.emplace_back(v - 1, v);
  shortest("chain", n, e, 1000000001);
  blocks("chain", n, e);
  trails("chain", n, e);
  e.emplace_back(n - 1, 0);
  cycles("ring", n, e);
  blocks("ring", n, e);
  e.pop_back();
  for (int i = 0; i < 200000; ++i) {
    int u = rng() % n, v = rng() % n;
    if (u != v) e.emplace_back(u, v);
  }
  shuffle(e.begin(), e.end(), rng);
  shortest("sparse", n, e, 1000000001);
  shortest("small-weights", n, e, 4);
  complement("sparse", n, e);
  cycles("sparse", n, e);
  blocks("sparse", n, e);
  for (auto& [u, v] : e) if (u > v) swap(u, v);
  cycles("dag", n, e);
  e.clear();
  for (int v = 1; v < n; ++v) e.emplace_back(0, v);
  complement("star", n, e);
  blocks("star", n, e);
  cycles("star", n, e);
  for (auto& [u, v] : e) { u = n - 1; --v; }
  complement("star-last", n, e);
  e.assign(300000, {0, 1});
  cycles("parallel", 2, e);
  blocks("isolates", n, e);
  trails("parallel", 2, e);
  e.clear();
  for (int v = 0, i = 0; i < 300000; ++i) {
    int u = rng() % n;
    e.emplace_back(v, u);
    v = u;
  }
  shuffle(e.begin(), e.end(), rng);
  trails("shuffled-walk", n, e);
  e.clear();
  for (int i = 0; i < n; ++i) e.emplace_back(i, i);
  trails("disconnected", n, e);
  e.clear();
  const int k = 800;
  for (int u = 0; u < k; ++u) for (int v = u + 1; v < k; ++v) e.emplace_back(u, v);
  cycles("dense", k, e);
  complement("complete", k, e);
  shuffle(e.begin(), e.end(), rng);
  cycles("dense-random", k, e);
  blocks("dense", k, e);
  erase_if(e, [](auto edge) { return edge.first + 1 == edge.second; });
  complement("inverse-path", k, e);
  size_t m = e.size();
  for (size_t i = 0; i < m; ++i) e.emplace_back(e[i].second, e[i].first);
  shortest("dense", k, e, 1000000001);
}
