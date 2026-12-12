#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace blueberry {
template<class Callback>
void enumerate_triangles(int n, const std::vector<std::pair<int, int>>& edges, Callback&& emit) {
  if (edges.size() < 3) return;
  std::vector<int> degree(n);
  for (auto [u, v] : edges) { ++degree[u]; ++degree[v]; }
  std::vector<int> offset(static_cast<std::size_t>(n) + 1);
  auto source = [&](int u, int v) {
    if (degree[u] == degree[v]) return std::min(u, v);
    return degree[u] < degree[v] ? u : v;
  };
  for (auto [u, v] : edges) ++offset[source(u, v)];
  int mid = 0;
  while (mid < n && (!offset[mid] || offset[mid] == degree[mid])) ++mid;
  if (mid == n || std::none_of(offset.begin(), offset.end(), [](int d) { return d > 1; })) return;
  for (int i = 0; i < n; ++i) offset[i + 1] += offset[i];
  std::vector<int> out(edges.size());
  for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
    auto [u, v] = *it;
    int a = source(u, v);
    out[--offset[a]] = u ^ v ^ a;
  }
  auto& mark = degree;
  std::fill(mark.begin(), mark.end(), -1);
  for (int u = 0; u < n; ++u) {
    int begin = offset[u], end = offset[u + 1];
    for (int i = begin; i < end; ++i) mark[out[i]] = u;
    if (end - begin < 2) continue;
    for (int i = begin; i < end; ++i) {
      int v = out[i], next_begin = offset[v], next_end = offset[v + 1];
      for (int j = next_begin; j < next_end; ++j) {
        int w = out[j];
        if (mark[w] == u) emit(u, v, w);
      }
    }
  }
}
}
