#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <limits>
#include <string_view>
#include <utility>
#include <vector>

namespace blueberry {

template <int Alphabet = 26, unsigned char First = 'a'>
class AhoCorasick {
  static_assert(Alphabet > 0 && static_cast<int>(First) + Alphabet <= 256);
  struct Node {
    std::array<int, Alphabet> next;
    int parent = -1, sole_edge_or_link = -1;
    Node() { next.fill(-1); }
  };
  std::vector<Node> nodes_;
  std::vector<std::pair<int, int>> order_;
  bool built_ = false;

  static int symbol(char c) {
    const int x = static_cast<unsigned char>(c) - static_cast<int>(First);
    assert(0 <= x && x < Alphabet);
    return x;
  }

 public:
  explicit AhoCorasick(int reserve_nodes = 0) {
    assert(reserve_nodes >= 0);
    nodes_.reserve(static_cast<std::size_t>(reserve_nodes));
    nodes_.emplace_back();
  }
  int size() const { return static_cast<int>(nodes_.size()); }

  int add(std::string_view pattern) {
    assert(!built_);
    int v = 0;
    while (!pattern.empty()) {
      const int u = nodes_[v].next[symbol(pattern.front())];
      if (u == -1) break;
      v = u;
      pattern.remove_prefix(1);
    }
    if (pattern.empty()) return v;
    assert(pattern.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()) - nodes_.size());
    int u = size();
    nodes_.resize(nodes_.size() + pattern.size());
    for (char c : pattern) {
      const int x = symbol(c);
      nodes_[u].parent = v;
      nodes_[v].sole_edge_or_link = nodes_[v].sole_edge_or_link == -1 ? x : Alphabet;
      nodes_[v].next[x] = u;
      v = u++;
    }
    return v;
  }

  void build() {
    if (built_) return;
    order_.reserve(nodes_.size() - 1);
    nodes_[0].sole_edge_or_link = 0;
    for (int& child : nodes_[0].next) {
      if (child == -1) child = 0;
      else order_.emplace_back(child, 0);
    }
    for (std::size_t head = 0; head < order_.size(); ++head) {
      const auto [v, failure] = order_[head];
      auto& node = nodes_[v];
      const auto& fallback = nodes_[failure].next;
      const int x = std::exchange(node.sole_edge_or_link, failure);
      if (x == -1) node.next = fallback;
      else if (x < Alphabet) {
        const int child = node.next[x];
        order_.emplace_back(child, fallback[x]);
        node.next = fallback;
        node.next[x] = child;
      } else {
        for (int i = 0; i < Alphabet; ++i) {
          if (node.next[i] == -1) node.next[i] = fallback[i];
          else order_.emplace_back(node.next[i], fallback[i]);
        }
      }
    }
    built_ = true;
  }

  int parent(int v) const {
    assert(0 <= v && v < size());
    return nodes_[v].parent;
  }
  int link(int v) const {
    assert(built_ && 0 <= v && v < size());
    return nodes_[v].sole_edge_or_link;
  }
  int next(int v, char c) const {
    assert(built_ && 0 <= v && v < size());
    return nodes_[v].next[symbol(c)];
  }

  std::vector<long long> count(std::string_view text) const {
    assert(built_);
    assert(text.size() < static_cast<std::size_t>(std::numeric_limits<long long>::max()));
    std::vector<long long> result(nodes_.size());
    int v = 0;
    for (char c : text) {
      v = next(v, c);
      ++result[v];
    }
    for (std::size_t i = order_.size(); i > 0; --i) {
      const auto [u, failure] = order_[i - 1];
      result[failure] += result[u];
    }
    ++result[0];
    return result;
  }
};

}
