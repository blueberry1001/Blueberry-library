#pragma once
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>
#include "blueberry/data-structure/linear-rmq.hpp"

namespace blueberry {
class LinearLCA {
  std::vector<int> depth_, first_, vertex_, prefix_, suffix_;
  std::vector<std::vector<int>> table_;
  int shift_;
  LinearRMQ<int> rmq_;
 public:
  explicit LinearLCA(const std::vector<std::vector<int>>& tree, int root = 0)
      : depth_(tree.size(), -1), first_(tree.size()), vertex_(tree.size()),
        prefix_(tree.size()), suffix_(tree.size()) {
    assert(!tree.empty() && tree.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max() / 2));
    assert(0 <= root && root < size());
    std::vector<int> stack{root};
    depth_[root] = 0;
    for (int i = 0; i < size(); ++i) {
      const int v = stack.back(); stack.pop_back();
      vertex_[i] = v;
      prefix_[i] = first_[v];
      first_[v] = i + 1;
      for (int w : tree[v]) {
        if (depth_[w] != -1) continue;
        first_[w] = i;
        depth_[w] = depth_[v] + 1;
        stack.push_back(w);
      }
    }
    rmq_ = LinearRMQ<int>(prefix_);
    const unsigned bits = std::bit_width(static_cast<unsigned>(size()));
    const int width = static_cast<int>(std::bit_ceil(bits));
    shift_ = std::countr_zero(static_cast<unsigned>(width));
    const int blocks = (size() + width - 1) >> shift_;
    table_.emplace_back(blocks);
    for (int start = 0; start < size(); start += width) {
      const int end = std::min(start + width, size());
      int low = size();
      for (int j = end - 1; j >= start; --j) {
        low = std::min(low, prefix_[j]);
        suffix_[j] = low;
      }
      table_[0][start >> shift_] = low;
      for (int j = start + 1; j < end; ++j) prefix_[j] = std::min(prefix_[j - 1], prefix_[j]);
    }
    for (int k = 1; (1 << k) <= blocks; ++k) {
      const int length = 1 << k;
      table_.emplace_back(blocks - length + 1);
      for (int j = 0; j + length <= blocks; ++j)
        table_[k][j] = std::min(table_[k - 1][j], table_[k - 1][j + length / 2]);
    }
  }
  int size() const { return static_cast<int>(depth_.size()); }
  int depth(int v) const { assert(0 <= v && v < size()); return depth_[v]; }
  int lca(int u, int v) const {
    assert(0 <= u && u < size() && 0 <= v && v < size());
    if (u == v) return u;
    const int l = std::min(first_[u], first_[v]), r = std::max(first_[u], first_[v]) - 1;
    const int a = l >> shift_, b = r >> shift_;
    if (a == b) return vertex_[rmq_.prod(l, r + 1)];
    int answer = std::min(suffix_[l], prefix_[r]);
    if (a + 1 < b) {
      const int k = std::bit_width(static_cast<unsigned>(b - a - 1)) - 1;
      answer = std::min(answer, std::min(table_[k][a + 1], table_[k][b - (1 << k)]));
    }
    return vertex_[answer];
  }
  int distance(int u, int v) const { return depth(u) + depth(v) - 2 * depth(lca(u, v)); }
};
}
