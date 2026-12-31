#pragma once
#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace blueberry {
template<class Callback>
void enumerate_cliques(int n, const std::vector<std::pair<int, int>>& edges, Callback&& emit) {
  if (!n) return;
  std::vector<int> clique;
  if (edges.empty()) {
    clique.push_back(0);
    for (int v = 0; v < n; ++v) { clique[0] = v; emit(static_cast<const std::vector<int>&>(clique)); }
    return;
  }
  std::vector<int> degree(n), offset(static_cast<std::size_t>(n) + 1), out(edges.size());
  for (auto [u, v] : edges) { ++degree[u]; ++degree[v]; }
  auto forward = [&](int u, int v) { return std::pair{degree[u], u} < std::pair{degree[v], v}; };
  int depth = 0;
  for (auto [u, v] : edges) depth = std::max(depth, ++offset[forward(u, v) ? u : v]);
  for (int v = 0; v < n; ++v) offset[v + 1] += offset[v];
  for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
    auto [u, v] = *it;
    if (!forward(u, v)) std::swap(u, v);
    out[--offset[u]] = v;
  }
  clique.reserve(depth + 1);
  auto& index = degree;
  std::fill(index.begin(), index.end(), -1);
  const int width = depth > 1 ? (depth + 63) / 64 : 0;
  std::vector<std::uint64_t> adj(depth * width), scratch((depth + 1) * width);
  for (int root = 0; root < n; ++root) {
    clique.assign(1, root);
    emit(static_cast<const std::vector<int>&>(clique));
    const int first = offset[root], d = offset[root + 1] - first;
    if (d <= 1) {
      if (d) { clique.push_back(out[first]); emit(static_cast<const std::vector<int>&>(clique)); }
      continue;
    }
    for (int i = 0; i < d; ++i) index[out[first + i]] = i;
    const int words = (d + 63) / 64;
    std::fill_n(adj.begin(), d * words, 0);
    for (int i = 0; i < d; ++i) {
      int v = out[first + i];
      for (int k = offset[v]; k < offset[v + 1]; ++k) {
        int j = index[out[k]];
        if (j >= 0) {
          int lo = std::min(i, j), hi = std::max(i, j);
          adj[lo * words + hi / 64] |= std::uint64_t{1} << (hi % 64);
        }
      }
    }
    for (int i = 0; i < d; ++i) index[out[first + i]] = -1;
    std::fill_n(scratch.begin(), words, ~std::uint64_t{});
    scratch[words - 1] >>= words * 64 - d;
    auto visit = [&](auto&& self, std::uint64_t* candidates) -> void {
      for (int i = 0; i < words; ++i) {
        for (auto bits = candidates[i]; bits; bits &= bits - 1) {
          const int v = i * 64 + std::countr_zero(bits);
          auto next = candidates + words;
          for (int j = 0; j < words; ++j) next[j] = candidates[j] & adj[v * words + j];
          clique.push_back(out[first + v]);
          emit(static_cast<const std::vector<int>&>(clique));
          self(self, next);
          clique.pop_back();
        }
      }
    };
    visit(visit, scratch.data());
  }
}
}
