#include <iostream>
#include <vector>
#include "blueberry/graph/heavy-light-decomposition.hpp"
int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n;
  std::cin >> n;
  std::vector<std::vector<int>> tree(n);
  for (int i = 1; i < n; ++i) {
    int u, v;
    std::cin >> u >> v;
    --u; --v;
    tree[u].push_back(v);
    tree[v].push_back(u);
  }

  std::vector<int> order(n);
  std::vector<char> seen(n);
  seen[0] = true;
  for (int i = 0, end = 1; i < n; ++i) {
    for (int v : tree[order[i]]) {
      if (seen[v]) continue;
      seen[v] = true;
      order[end++] = v;
    }
  }
  const blueberry::HLD hld(tree, order.back());
  int b = 0;
  for (int v = 1; v < n; ++v)
    if (hld.depth(v) > hld.depth(b)) b = v;

  int q;
  std::cin >> q;
  while (q--) {
    int u, k;
    std::cin >> u >> k;
    --u;
    if (k <= hld.depth(u)) {
      std::cout << (hld.kth_ancestor(u, k) + 1) << '\n';
    } else if (k > hld.depth(b)) {
      std::cout << -1 << '\n';
    } else {
      int d = hld.distance(u, b);
      std::cout << (k <= d ? hld.kth_ancestor(b, d - k) + 1 : -1) << '\n';
    }
  }
}
