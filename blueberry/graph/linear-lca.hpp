#pragma once
#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>
#include "blueberry/data-structure/linear-rmq.hpp"

namespace blueberry {
class LinearLCA {
  std::vector<int> depth_, first_, parent_;
  LinearRMQ<int> rmq_;
 public:
  explicit LinearLCA(const std::vector<std::vector<int>>& tree, int root = 0)
      : depth_(tree.size(), -1), first_(tree.size()) {
    assert(!tree.empty() && tree.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max() / 2));
    assert(0 <= root && root < size());
    std::vector<int> stack{root}, depths;
    parent_.reserve(tree.size()); depths.reserve(tree.size());
    first_[root] = root;
    depth_[root] = 0;
    while (!stack.empty()) {
      const int v = stack.back(); stack.pop_back();
      parent_.push_back(first_[v]); depths.push_back(depth_[v]);
      first_[v] = static_cast<int>(parent_.size());
      for (int w : tree[v]) {
        if (depth_[w] != -1) continue;
        first_[w] = v; depth_[w] = depth_[v] + 1;
        stack.push_back(w);
      }
    }
    rmq_ = LinearRMQ<int>(depths);
  }
  int size() const { return static_cast<int>(depth_.size()); }
  int depth(int v) const { assert(0 <= v && v < size()); return depth_[v]; }
  int lca(int u, int v) const {
    assert(0 <= u && u < size() && 0 <= v && v < size());
    if (u == v) return u;
    int l = first_[u], r = first_[v];
    if (l > r) std::swap(l, r);
    return parent_[rmq_.argmin(l, r)];
  }
  int distance(int u, int v) const { return depth(u) + depth(v) - 2 * depth(lca(u, v)); }
};
}
