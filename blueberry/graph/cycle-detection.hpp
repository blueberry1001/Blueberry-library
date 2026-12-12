#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace blueberry {
template<bool Directed>
std::vector<int> find_cycle(int n, const std::vector<std::pair<int, int>>& edges) {
  if (edges.empty()) return {};
  const int m = static_cast<int>(edges.size());
  std::vector<int> next(n, Directed ? 0 : -1), end(Directed ? n : 0), adj, depth(n);
  if constexpr (Directed) {
    if (std::is_sorted(edges.begin(), edges.end(), [](auto a, auto b) { return a.first < b.first; })) {
      int i = 0;
      for (int v = 0; v < n; ++v) {
        next[v] = i;
        while (i < m && edges[i].first == v) ++i;
        end[v] = i;
      }
    } else {
      for (auto [u, v] : edges) ++end[u];
      for (int v = 1; v < n; ++v) end[v] += end[v - 1];
      next = end;
      adj.resize(m);
      for (int i = m; i-- > 0;) adj[--next[edges[i].first]] = i;
    }
  } else {
    adj.resize(2 * edges.size());
    for (int i = m; i-- > 0;) {
      auto [u, v] = edges[i];
      adj[2u * i] = std::exchange(next[u], i);
      adj[2u * i + 1] = std::exchange(next[v], i);
    }
  }
  std::vector<std::pair<int, int>> stack;
  stack.reserve(n);
  for (int root = 0; root < n; ++root) {
    if (depth[root]) continue;
    stack.emplace_back(root, -1);
    depth[root] = 1;
    while (!stack.empty()) {
      auto [v, incoming] = stack.back();
      int id = next[v];
      if (id == (Directed ? end[v] : -1)) { depth[v] = -1; stack.pop_back(); continue; }
      if constexpr (Directed) {
        ++next[v];
        if (!adj.empty()) id = adj[id];
      }
      auto [a, b] = edges[id];
      if constexpr (!Directed) {
        next[v] = adj[2u * id + (a != v)];
        if (id == incoming) continue;
      }
      int u = Directed ? b : (a ^ b ^ v);
      if (depth[u] > 0) {
        std::vector<int> cycle;
        cycle.reserve(stack.size() - depth[u] + 1);
        for (std::size_t i = depth[u]; i < stack.size(); ++i) cycle.push_back(stack[i].second);
        cycle.push_back(id);
        return cycle;
      }
      if (!depth[u]) {
        stack.emplace_back(u, id);
        depth[u] = static_cast<int>(stack.size());
      }
    }
  }
  return {};
}
}
