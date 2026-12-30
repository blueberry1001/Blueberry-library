#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include "blueberry/graph/lowest-common-ancestor.hpp"
#include "blueberry/graph/rerooting.hpp"
int main(int argc, char** argv) {
  if (argc != 2) return 2;
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  std::ifstream in(argv[1]);
  int n, q;
  if (!(in >> n) || n < 2 || n > 200000) return 2;
  std::vector<std::vector<int>> g(n);
  std::vector<std::pair<int, int>> edges;
  for (int i = 1; i < n; ++i) {
    int u, v;
    if (!(in >> u >> v) || u < 1 || u >= v || v > n) return 2;
    --u; --v;
    g[u].push_back(v);
    g[v].push_back(u);
    edges.emplace_back(u, v);
  }
  auto far = blueberry::rerooting(n, edges, 0,
      [](int a, int b) { return std::max(a, b); },
      [](int d, int) { return d; },
      [](int d, int, int, int) { return d + 1; });
  blueberry::LowestCommonAncestor lca(g);
  if (!(in >> q) || q < 1 || q > 200000) return 2;
  while (q--) {
    int u, k, v;
    if (!(in >> u >> k) || u < 1 || u > n || k < 1 || k > n) return 2;
    if (!(std::cin >> v)) return 1;
    if (v == -1 ? k <= far[u - 1] : v < 1 || v > n || lca.distance(u - 1, v - 1) != k) return 1;
  }
  std::string extra;
  return std::cin >> extra || in >> extra;
}
