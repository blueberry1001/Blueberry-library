#include <iostream>
#include <utility>
#include <vector>
#include "blueberry/graph/tree-diameter.hpp"
int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n, q;
  std::cin >> n;
  std::vector<std::vector<std::pair<int, int>>> g(n);
  for (int i = 1; i < n; ++i) {
    int u, v;
    std::cin >> u >> v;
    --u; --v;
    g[u].emplace_back(v, 1);
    g[v].emplace_back(u, 1);
  }
  auto [d, p] = blueberry::tree_diameter(g);
  std::cin >> q;
  std::vector<int> first(n, -1), next(q), k(q), ans(q, -1);
  for (int j = 0; j < q; ++j) {
    int u;
    std::cin >> u >> k[j];
    if (k[j] > d) continue;
    --u;
    next[j] = first[u];
    first[u] = j;
  }
  std::vector<int> path(n);
  std::vector<std::pair<int, int>> stack;
  for (int root : {p.back(), p.front()}) {
    stack.emplace_back(root, 0);
    while (!stack.empty()) {
      auto [v, h] = stack.back();
      stack.pop_back();
      path[h] = v;
      for (int j = first[v]; j != -1; j = next[j]) {
        if (k[j] <= h) ans[j] = path[h - k[j]] + 1;
      }
      for (auto [w, cost] : g[v]) if (!h || w != path[h - 1]) stack.emplace_back(w, h + 1);
    }
  }
  for (int v : ans) std::cout << v << '\n';
}
