#include <chrono>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <tuple>
#include <vector>
#include "blueberry/graph/dijkstra.hpp"
#include "blueberry/utility/fast-io.hpp"

int main() {
  blueberry::FastInput<> in;
  int n, m, s, t;
  if (!in.read(n) || !in.read(m) || !in.read(s) || !in.read(t)) return 1;
  std::vector<std::tuple<int, int, long long>> edges;
  edges.reserve(m);
  for (int i = 0; i < m; ++i) {
    int u, v;
    long long w;
    if (!in.read(u) || !in.read(v) || !in.read(w)) return 1;
    edges.emplace_back(u, v, w);
  }
  auto begin = std::chrono::steady_clock::now();
  auto start = std::clock();
  blueberry::WeightedCsrGraph<long long> graph(n, edges);
  auto ticks = std::clock() - start;
  auto wall = std::chrono::steady_clock::now() - begin;
  std::ifstream status("/proc/self/status");
  long peak = 0;
  for (std::string label; status >> label;) {
    if (label == "VmHWM:") { status >> peak; break; }
    std::getline(status, label);
  }
  if (!peak || !ticks) return 1;
  std::uint64_t h = n;
  for (int u = 0; u < n; ++u) {
    h = h * 1000003 + graph[u].size();
    for (auto [v, w] : graph[u]) h = (h * 1000003 + v) * 1000003 + w;
  }
  std::cout << h << ',' << ticks * 1000000000LL / CLOCKS_PER_SEC << ','
            << std::chrono::duration_cast<std::chrono::nanoseconds>(wall).count() << ',' << peak << '\n';
}
