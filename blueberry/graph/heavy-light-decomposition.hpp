#pragma once

#include <algorithm>
#include <cassert>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

namespace blueberry {

class HeavyLightDecomposition {
 public:
  explicit HeavyLightDecomposition(const std::vector<std::vector<int>>& tree, int root = 0)
      : n_(static_cast<int>(tree.size())),
        root_(root),
        parent_(n_, -1),
        subtree_size_(n_, 1),
        nodes_(n_) {
    assert(n_ > 0);
    assert(0 <= root && root < n_);

    std::vector<int> order(n_);
    int count = 1;
    order[0] = root;
    parent_[root] = root;
    nodes_[root] = {0, 0, 0, root};
    for (int i = 0; i < count; ++i) {
      const int v = order[i];
      for (const int to : tree[v]) {
        assert(0 <= to && to < n_);
        if (parent_[to] != -1) continue;
        parent_[to] = v;
        order[count++] = to;
      }
      single_chain_ &= count - i <= 2;
    }
    assert(count == n_);
    if (single_chain_) {
      vertex_at_ = std::move(order);
      for (int i = 0; i < n_; ++i) {
        const int v = vertex_at_[i];
        nodes_[v] = {i, i, 0, root_};
        subtree_size_[v] = n_ - i;
      }
      return;
    }
    std::vector<int> heavy(n_, -1);
    for (int i = n_ - 1; i > 0; --i) {
      const int v = order[i], p = parent_[v];
      subtree_size_[p] += subtree_size_[v];
      if (heavy[p] == -1 || subtree_size_[heavy[p]] <= subtree_size_[v]) heavy[p] = v;
    }

    vertex_at_.resize(n_);
    auto& right = vertex_at_;
    right[root] = n_;
    for (int i = 1; i < n_; ++i) {
      const int v = order[i], p = parent_[v];
      auto& x = nodes_[v];
      x.depth = nodes_[p].depth + 1;
      if (v == heavy[p]) {
        x.in = nodes_[p].in + 1;
        x.head_in = nodes_[p].head_in;
        x.head_parent = nodes_[p].head_parent;
      } else {
        right[p] -= subtree_size_[v];
        x.in = x.head_in = right[p];
        x.head_parent = p;
      }
      right[v] = x.in + subtree_size_[v];
    }
    for (int v = 0; v < n_; ++v) vertex_at_[nodes_[v].in] = v;
  }

  int size() const { return n_; }
  int root() const { return root_; }

  int parent(int v) const {
    check_vertex(v);
    return parent_[v];
  }

  int depth(int v) const {
    check_vertex(v);
    return nodes_[v].depth;
  }

  int subtree_size(int v) const {
    check_vertex(v);
    return subtree_size_[v];
  }

  int head(int v) const {
    check_vertex(v);
    return vertex_at_[nodes_[v].head_in];
  }

  int in(int v) const {
    check_vertex(v);
    return single_chain_ ? n_ - subtree_size_[v] : nodes_[v].in;
  }

  int out(int v) const {
    check_vertex(v);
    return nodes_[v].in + subtree_size_[v];
  }

  int vertex_at(int position) const {
    assert(0 <= position && position < n_);
    return vertex_at_[position];
  }

  int edge_index(int u, int v) const {
    check_vertex(u);
    check_vertex(v);
    assert(parent_[u] == v || parent_[v] == u);
    return nodes_[u].depth < nodes_[v].depth ? nodes_[v].in : nodes_[u].in;
  }

  std::pair<int, int> subtree_range(int v, bool edge = false) const {
    check_vertex(v);
    return {nodes_[v].in + static_cast<int>(edge), nodes_[v].in + subtree_size_[v]};
  }

  bool is_ancestor(int ancestor, int descendant) const {
    check_vertex(ancestor);
    check_vertex(descendant);
    const int offset = nodes_[descendant].in - nodes_[ancestor].in;
    return static_cast<unsigned>(offset) < static_cast<unsigned>(subtree_size_[ancestor]);
  }

  int lca(int u, int v) const {
    check_vertex(u);
    check_vertex(v);
    if (nodes_[u].head_in == nodes_[v].head_in) return nodes_[u].in < nodes_[v].in ? u : v;
    if (nodes_[u].head_parent == nodes_[v].head_parent) return nodes_[u].head_parent;
    while (nodes_[u].head_in != nodes_[v].head_in) {
      if (nodes_[u].head_in > nodes_[v].head_in) u = nodes_[u].head_parent;
      else v = nodes_[v].head_parent;
    }
    return nodes_[u].in < nodes_[v].in ? u : v;
  }

  int kth_ancestor(int v, int distance) const {
    check_vertex(v);
    assert(0 <= distance && distance <= nodes_[v].depth);
    while (nodes_[v].in - nodes_[v].head_in < distance) {
      distance -= nodes_[v].in - nodes_[v].head_in + 1;
      v = nodes_[v].head_parent;
    }
    return vertex_at_[nodes_[v].in - distance];
  }

  int kth(int v, int distance) const { return kth_ancestor(v, distance); }

  int distance(int u, int v) const {
    const int ancestor = lca(u, v);
    return (nodes_[u].depth - nodes_[ancestor].depth) + (nodes_[v].depth - nodes_[ancestor].depth);
  }

  int jump(int u, int v, int distance) const {
    check_vertex(u);
    check_vertex(v);
    if (nodes_[u].head_in == nodes_[v].head_in) {
      const int x = nodes_[u].in, y = nodes_[v].in;
      assert(0 <= distance && distance <= std::max(x, y) - std::min(x, y));
      return vertex_at_[x < y ? x + distance : x - distance];
    }
    const int ancestor = lca(u, v);
    const int up = nodes_[u].depth - nodes_[ancestor].depth;
    const int length = up + (nodes_[v].depth - nodes_[ancestor].depth);
    assert(0 <= distance && distance <= length);
    if (distance <= up) return kth_ancestor(u, distance);
    return kth_ancestor(v, length - distance);
  }

  template <class F>
  void path_query(int u, int v, F&& f, bool edge = false) const {
    check_vertex(u);
    check_vertex(v);
    auto finish = [&](int x, int y) {
      if (!edge || x != y) invoke(f, std::min(x, y) + static_cast<int>(edge), std::max(x, y) + 1, x > y);
    };
    if (single_chain_) {
      finish(in(u), in(v));
      return;
    }
    int tail[std::numeric_limits<int>::digits], count = 0;
    while (nodes_[u].head_in != nodes_[v].head_in) {
      if (nodes_[u].in > nodes_[v].in) {
        invoke(f, nodes_[u].head_in, nodes_[u].in + 1, true);
        u = nodes_[u].head_parent;
      } else {
        tail[count++] = v;
        v = nodes_[v].head_parent;
      }
    }
    finish(nodes_[u].in, nodes_[v].in);
    while (count) {
      v = tail[--count];
      invoke(f, nodes_[v].head_in, nodes_[v].in + 1, false);
    }
  }

  template <class F>
  void vertex_query(int u, int v, F&& f) const {
    path_query(u, v, std::forward<F>(f), false);
  }

  template <class F>
  void edge_query(int u, int v, F&& f) const {
    path_query(u, v, std::forward<F>(f), true);
  }

  template <class F>
  void vertex_query(int v, F&& f) const {
    check_vertex(v);
    invoke(f, nodes_[v].in, nodes_[v].in + 1, false);
  }

  template <class F>
  void subtree_query(int v, F&& f, bool edge = false) const {
    const auto [left, right] = subtree_range(v, edge);
    if (left < right) invoke(f, left, right, false);
  }

 private:
  template <class F>
  static void invoke(F& f, int left, int right, bool reversed) {
    if constexpr (std::is_invocable_v<F&, int, int, bool>) {
      f(left, right, reversed);
    } else {
      static_assert(std::is_invocable_v<F&, int, int>);
      f(left, right);
    }
  }

  void check_vertex([[maybe_unused]] int v) const { assert(0 <= v && v < n_); }

  int n_;
  int root_;
  bool single_chain_ = true;
  std::vector<int> parent_;
  std::vector<int> subtree_size_;
  struct Node { int depth, in, head_in, head_parent; };
  std::vector<Node> nodes_;
  std::vector<int> vertex_at_;
};

using HLD = HeavyLightDecomposition;

}
