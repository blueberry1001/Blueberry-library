#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "blueberry/graph/dijkstra.hpp"
#include "blueberry/graph/eulerian-trail.hpp"

using namespace std;
using namespace blueberry;

template<class Run, class Check, class Sample>
void measure(int batch, Run run, Check check, Sample sample) {
  uint64_t expected;
  {
    auto result = run();
    check(result);
    expected = sample(result);
  }
  uint64_t sum = 0;
  auto start = chrono::steady_clock::now();
  auto cpu = clock();
  for (int i = 0; i < batch; ++i) sum += sample(run());
  auto ticks = clock() - cpu;
  auto wall = chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now() - start).count();
  if (sum != expected * batch) throw runtime_error("inconsistent result");
  cout << expected << ' ' << ticks * 1000000000LL / CLOCKS_PER_SEC << ' ' << wall << '\n';
}

void shortest(bool official, int batch) {
  int n = 100000, m = n - 1, s = 0, t = n - 1;
  if (official && (!(cin >> n >> m >> s >> t) || n != 500000 || m != n - 1 ||
                   s < 0 || s >= n || t < 0 || t >= n)) throw runtime_error("expected line_00.in");
  WeightedGraph<long long> graph(n);
  mt19937 rng(20261212);
  rng.discard(7);
  for (int i = 0; i < m; ++i) {
    int u = i, v = i + 1;
    long long w;
    if (!official) w = rng() % 1000000001;
    else if (!(cin >> u >> v >> w) || u < 0 || u >= n || v < 0 || v >= n || w != 1000000000)
      throw runtime_error("invalid line edge");
    graph[u].push_back({v, w});
  }
  auto check = [&](const auto& r) {
    long long d = 0;
    int v = s, p = -1;
    for (int i = 0; i < n; ++i) {
      if (r.distance.at(v) != d || r.parent.at(v) != p) throw runtime_error("wrong shortest path");
      if (i == n - 1) break;
      if (graph[v].size() != 1) throw runtime_error("expected a chain");
      p = v;
      d += graph[v][0].cost;
      v = graph[v][0].to;
    }
    if (v != t || !graph[t].empty()) throw runtime_error("wrong endpoint");
  };
  const long long inf = official ? 1LL << 62 : numeric_limits<long long>::max();
  measure(batch, [&] { return dijkstra(graph, s, inf); }, check, [&](const auto& r) {
    return r.parent.size() * 1000003ULL + r.parent.front() * 31ULL + r.parent.back() + r.distance[t];
  });
}

void trail(bool valid, int batch) {
  constexpr int m = 300000;
  vector<pair<int, int>> edges(m, {0, 1});
  if (valid) for (int i = 1; i < m; i += 2) edges[i] = {1, 0};
  auto check = [&](const auto& r) {
    if (r.exists() != valid || r.vertices().size() != (valid ? m + 1 : 0) ||
        r.edges().size() != (valid ? m : 0)) throw runtime_error("wrong existence or size");
    if (!valid) return;
    for (int i = 0; i < m; ++i)
      if (r.edges()[i] != i || r.vertices()[i] != i % 2) throw runtime_error("wrong traversal");
    if (r.vertices().back() != 0) throw runtime_error("wrong final vertex");
  };
  measure(batch, [&] { return EulerianTrail<true>(2, edges); }, check, [](const auto& r) {
    return r.vertices().size() * 1000003ULL + r.edges().size() + (r.exists() ? r.edges().back() + 1 : 0);
  });
}

int main(int argc, char** argv) {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  if (argc != 3) return 1;
  string name = argv[1];
  int batch = stoi(argv[2]);
  if (batch <= 0) return 1;
  if (name == "dijkstra-list-chain") shortest(false, batch);
  else if (name == "dijkstra-list-line_00") shortest(true, batch);
  else if (name == "trail-D-parallel") trail(false, batch);
  else if (name == "trail-D-roundtrip") trail(true, batch);
  else return 1;
}
