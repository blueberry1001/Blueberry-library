#pragma once
#include <cstddef>
#include <numeric>
#include <vector>

namespace blueberry {
inline std::vector<std::vector<int>> complement_components(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<int> left(n), mark(n, -1);
  std::iota(left.begin(), left.end(), 0);
  std::vector<std::vector<int>> result;
  for (int first = 0, end = n; first < end; ++first) {
    const int root = left[first];
    auto& component = result.emplace_back();
    if (graph[root].size() < static_cast<std::size_t>((end - first) / 2)) component.reserve(end - first);
    component.push_back(root);
    for (std::size_t head = 0; head < component.size() && first + 1 < end; ++head) {
      const int v = component[head];
      for (int u : graph[v]) mark[u] = v;
      int tail = first + 1;
      for (int i = tail; i < end; ++i) {
        const int u = left[i];
        if (mark[u] == v) left[tail++] = u;
        else component.push_back(u);
      }
      end = tail;
    }
  }
  return result;
}
}
