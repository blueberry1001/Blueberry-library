#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace blueberry {

template<bool Directed>
class EulerianTrail {
 public:
  EulerianTrail(int n, const std::vector<std::pair<int, int>>& edges, int start = -1) {
    const int m = static_cast<int>(edges.size());
    if (!m) {
      if (n) vertices_.push_back(start == -1 ? 0 : start);
      exists_ = true;
      return;
    }
    std::vector<std::size_t> offset(static_cast<std::size_t>(n) + 1);
    std::vector<int> indegree(Directed ? n : 0);
    for (const auto& [u, v] : edges) {
      ++offset[u + 1];
      if constexpr (Directed) ++indegree[v];
      else ++offset[v + 1];
    }
    int first = -1, starts = 0, ends = 0;
    for (int v = 0; v < n; ++v) {
      if constexpr (Directed) {
        const int degree = static_cast<int>(offset[v + 1]) - indegree[v];
        if (degree < -1 || degree > 1) return;
        if (degree == 1) { first = v; ++starts; }
        if (degree == -1) ++ends;
      } else if (offset[v + 1] & 1) { first = v; ++starts; }
    }
    if constexpr (Directed) {
      if (!((starts == 0 && ends == 0) || (starts == 1 && ends == 1))) return;
      if (start != -1 && starts && start != first) return;
    } else {
      if (starts != 0 && starts != 2) return;
      if (start != -1 && starts && !(offset[start + 1] & 1)) return;
    }
    if (start == -1) {
      start = first;
      if (start == -1) {
        start = 0;
        for (int v = 0; v < n; ++v) if (offset[v + 1]) { start = v; break; }
      }
    }
    if (!offset[start + 1]) return;
    for (int v = 0; v < n; ++v) offset[v + 1] += offset[v];
    std::vector<int> adjacency(offset.back());
    auto next = offset;
    for (int id = 0; id < m; ++id) {
      const auto [u, v] = edges[id];
      adjacency[next[u]++] = id;
      if constexpr (!Directed) adjacency[next[v]++] = id;
    }
    next = offset;
    std::vector<unsigned char> used(Directed ? 0 : m);
    vertices_.resize(m + 1);
    edges_.resize(m);
    vertices_[0] = start;
    int depth = 0, remaining = m;
    while (depth < remaining) {
      int v = vertices_[depth];
      if constexpr (!Directed) {
        while (next[v] < offset[v + 1] && used[adjacency[next[v]]]) ++next[v];
      }
      if (next[v] < offset[v + 1]) {
        const int id = adjacency[next[v]++];
        if constexpr (!Directed) used[id] = true;
        edges_[depth] = id;
        const auto [a, b] = edges[id];
        vertices_[++depth] = Directed ? b : (a ^ b ^ v);
      } else {
        vertices_[remaining] = v;
        if (!depth) { vertices_.clear(); edges_.clear(); return; }
        edges_[--remaining] = edges_[--depth];
      }
    }
    exists_ = true;
  }

  bool exists() const { return exists_; }
  const std::vector<int>& vertices() const { return vertices_; }
  const std::vector<int>& edges() const { return edges_; }

 private:
  bool exists_ = false;
  std::vector<int> vertices_, edges_;
};

}
