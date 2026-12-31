#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace blueberry {

template <class T, class Merge, class AddVertex, class Transfer>
std::vector<T> rerooting(int n, const std::vector<std::pair<int, int>>& edges,
                        T identity, Merge merge, AddVertex add_vertex, Transfer transfer) {
  if (n == 0) return {};
  std::vector<std::size_t> start(static_cast<std::size_t>(n) + 1);
  for (auto [u, v] : edges) {
    ++start[u];
    ++start[v];
  }
  for (std::size_t v = 1; v < start.size(); ++v) start[v] += start[v - 1];
  std::vector<std::pair<int, int>> graph(2 * edges.size());
  for (int id = n - 2; id >= 0; --id) {
    const auto [u, v] = edges[id];
    graph[--start[u]] = {v, id};
    graph[--start[v]] = {u, id};
  }

  std::vector<int> parent(n), order;
  order.reserve(n);
  order.push_back(0);
  for (int i = 0; i < n; ++i) {
    const int v = order[i];
    for (auto j = start[v]; j < start[v + 1]; ++j) {
      const int to = graph[j].first;
      if (to == parent[v]) continue;
      parent[to] = v;
      order.push_back(to);
    }
  }

  std::vector<T> dp(n, identity), result(n, identity);
  for (auto it = order.rbegin(); it != order.rend(); ++it) {
    const int v = *it;
    T value = identity;
    for (auto j = start[v]; j < start[v + 1]; ++j) {
      const auto [to, id] = graph[j];
      if (to == parent[v]) continue;
      dp[to] = transfer(result[to], id, to, v);
      value = merge(value, dp[to]);
    }
    result[v] = add_vertex(value, v);
  }

  for (const int v : order) {
    T prefix = identity;
    for (auto j = start[v]; j < start[v + 1]; ++j) {
      const int to = graph[j].first;
      if (to != parent[v]) result[to] = prefix;
      prefix = merge(prefix, dp[to == parent[v] ? v : to]);
    }
    result[v] = add_vertex(prefix, v);
    T suffix = identity;
    for (auto j = start[v + 1]; j > start[v];) {
      const auto [to, id] = graph[--j];
      if (to == parent[v]) {
        suffix = merge(dp[v], suffix);
      } else {
        T value = merge(result[to], suffix);
        suffix = merge(dp[to], suffix);
        dp[to] = transfer(add_vertex(value, v), id, v, to);
      }
    }
  }
  return result;
}

}
