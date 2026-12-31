#include <iostream>
#include <vector>
#include "blueberry/data-structure/fenwick-tree.hpp"
#include "blueberry/graph/heavy-light-decomposition.hpp"
int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n, q;
  std::cin >> n >> q;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  std::vector<std::vector<int>> g(n);
  for (int i = 1; i < n; ++i) {
    int u, v;
    std::cin >> u >> v;
    g[u].push_back(v);
    g[v].push_back(u);
  }
  blueberry::HLD hld(g);
  std::vector<long long> ordered(n);
  for (int v = 0; v < n; ++v) ordered[hld.in(v)] = a[v];
  blueberry::FenwickTree<long long> bit(ordered);
  while (q--) {
    int type;
    std::cin >> type;
    if (type == 0) {
      int v;
      long long x;
      std::cin >> v >> x;
      bit.add(hld.in(v), x);
    } else {
      int u, v;
      std::cin >> u >> v;
      long long ans = 0;
      hld.vertex_query(u, v, [&](int l, int r) { ans += bit.sum(l, r); });
      std::cout << ans << '\n';
    }
  }
}
