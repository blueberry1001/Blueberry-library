#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace blueberry {

class LowLink {
 public:
  LowLink(int n, const std::vector<std::pair<int, int>>& edges) {
    const int m = static_cast<int>(edges.size());
    bridge_.assign(m, false);
    articulation_.assign(n, false);
    component_.assign(n, -1);
    if (!m) { for (int v = 0; v < n; ++v) component_[v] = v; component_count_ = n; return; }
    std::vector<unsigned> offset(static_cast<std::size_t>(n) + 1);
    for (auto [u, v] : edges) if (u != v) { ++offset[u + 1]; ++offset[v + 1]; }
    for (int v = 0; v < n; ++v) offset[v + 1] += offset[v];
    std::vector<std::pair<int, int>> graph(offset.back());
    auto next = offset;
    for (int id = 0; id < m; ++id) {
      auto [u, v] = edges[id];
      if (u == v) continue;
      graph[next[u]++] = {v, id}; graph[next[v]++] = {u, id};
    }
    next = offset;
    struct Frame { int v, incoming, low; };
    std::vector<Frame> stack;
    std::vector<int> order(n, -1), active;
    stack.reserve(n); active.reserve(n);
    int timer = 0;
    for (int root = 0; root < n; ++root) {
      if (order[root] != -1) continue;
      if (offset[root] == offset[root + 1]) { component_[root] = root; continue; }
      int children = 0;
      order[root] = timer++;
      stack.push_back({root, -1, order[root]});
      active.push_back(root);
      while (!stack.empty()) {
        const auto [v, incoming, low] = stack.back();
        if (next[v] < offset[v + 1]) {
          const auto [to, id] = graph[next[v]++];
          if (id == incoming) continue;
          if (order[to] == -1) {
            if (v == root) ++children;
            order[to] = timer++;
            stack.push_back({to, id, order[to]});
            active.push_back(to);
          } else {
            stack.back().low = std::min(low, order[to]);
          }
        } else {
          stack.pop_back();
          if (!stack.empty()) {
            auto& p = stack.back();
            p.low = std::min(p.low, low);
            if (low >= order[p.v]) articulation_[p.v] = true;
            if (low <= order[p.v]) continue;
            bridge_[incoming] = true;
          }
          int u;
          do {
            u = active.back(); active.pop_back();
            component_[u] = v;
          } while (u != v);
        }
      }
      articulation_[root] = children > 1;
    }
    for (int id = 0; id < m; ++id) if (bridge_[id]) bridges_.push_back(id);
    std::fill(order.begin(), order.end(), -1);
    for (int v = 0; v < n; ++v) {
      if (articulation_[v]) articulation_points_.push_back(v);
      int& id = order[component_[v]];
      if (id == -1) id = component_count_++;
      component_[v] = id;
    }
  }

  int size() const { return static_cast<int>(component_.size()); }

  bool is_bridge(int edge_id) const {
    return bridge_[edge_id];
  }

  bool is_articulation(int v) const {
    return articulation_[v];
  }

  const std::vector<int>& bridges() const { return bridges_; }
  const std::vector<int>& articulation_points() const { return articulation_points_; }

  int component(int v) const {
    return component_[v];
  }

  std::vector<std::vector<int>> groups() const {
    std::vector<std::vector<int>> result(component_count_);
    for (int v = 0; v < size(); ++v) result[component_[v]].push_back(v);
    return result;
  }

 private:
  int component_count_ = 0;
  std::vector<unsigned char> bridge_, articulation_;
  std::vector<int> bridges_, articulation_points_, component_;
};

}
