#pragma once
#include <bit>
#include <cassert>
#include <cstddef>
#include <limits>
#include <vector>

namespace blueberry {

template <class T>
class PersistentArray {
  friend class PersistentUnionFind;
  struct Node { int child[4]{}; };
  struct Leaf {
    T value;
    explicit Leaf(const T& x) : value(x) {}
  };
  int n_ = 0;
  int height_ = 0;
  T initial_{};
  std::vector<Node> nodes_{Node{}};
  std::vector<Leaf> values_;
  std::vector<int> roots_{0};

  int append(Node node) {
    assert(nodes_.size() < static_cast<std::size_t>(std::numeric_limits<int>::max()));
    nodes_.push_back(node);
    return static_cast<int>(nodes_.size()) - 1;
  }
  int leaf(const T& value) {
    assert(values_.size() < static_cast<std::size_t>(std::numeric_limits<int>::max()));
    values_.emplace_back(value);
    return static_cast<int>(values_.size());
  }
  int build() {
    int first = 1;
    for (int count = n_; count > 1; count = (count + 3) / 4) {
      const int next = static_cast<int>(nodes_.size());
      for (int i = 0; i < count; i += 4) {
        Node node;
        for (int j = 0; j < 4 && i + j < count; ++j) node.child[j] = first + i + j;
        append(node);
      }
      first = next;
    }
    return first;
  }
  static int digit(int p, int height) { return (p >> (2 * (height - 1))) & 3; }
  int update(int node, int height, int p, const T& value) {
    if (!height) return leaf(value);
    const int i = digit(p, height);
    Node copy = nodes_[node];
    copy.child[i] = update(copy.child[i], height - 1, p, value);
    return append(copy);
  }
  int update_two(int node, int height, int p, T pv, int q, T qv) {
    const int i = digit(p, height);
    const int j = digit(q, height);
    Node copy = nodes_[node];
    if (i == j) copy.child[i] = update_two(copy.child[i], height - 1, p, pv, q, qv);
    else {
      copy.child[i] = update(copy.child[i], height - 1, p, pv);
      copy.child[j] = update(copy.child[j], height - 1, q, qv);
    }
    return append(copy);
  }
  int set_two(int version, int p, T pv, int q, T qv) {
    check_version(version);
    assert(roots_.size() < static_cast<std::size_t>(std::numeric_limits<int>::max()));
    assert(0 <= p && p < q && q < n_);
    int node = update_two(roots_[version], height_, p, pv, q, qv);
    roots_.push_back(node);
    return versions() - 1;
  }
  void check_version([[maybe_unused]] int version) const {
    assert(0 <= version && static_cast<std::size_t>(version) < roots_.size());
  }
  static int height(int n) {
    return n <= 1 ? 0 : (std::bit_width(static_cast<unsigned>(n - 1)) + 1) / 2;
  }

 public:
  PersistentArray() = default;
  explicit PersistentArray(int n, const T& initial = T{}) : n_(n), initial_(initial) {
    assert(n >= 0);
    height_ = height(n_);
  }
  explicit PersistentArray(const std::vector<T>& values) {
    assert(values.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max() / 2));
    n_ = static_cast<int>(values.size());
    height_ = height(n_);
    values_.reserve(2 * values.size());
    for (const T& value : values) values_.emplace_back(value);
    if (n_) roots_[0] = build();
  }
  int size() const { return n_; }
  int versions() const { return static_cast<int>(roots_.size()); }
  int fork(int version) {
    check_version(version);
    assert(roots_.size() < static_cast<std::size_t>(std::numeric_limits<int>::max()));
    int node = roots_[version];
    roots_.push_back(node);
    return versions() - 1;
  }
  T get(int version, int p) const {
    check_version(version);
    assert(0 <= p && p < n_);
    int node = roots_[version];
    if (!node) return initial_;
    for (int h = height_; h; --h) {
      node = nodes_[node].child[digit(p, h)];
      if (!node) return initial_;
    }
    return values_[node - 1].value;
  }
  int set(int version, int p, const T& value) {
    check_version(version);
    assert(0 <= p && p < n_);
    assert(roots_.size() < static_cast<std::size_t>(std::numeric_limits<int>::max()));
    int node = update(roots_[version], height_, p, value);
    roots_.push_back(node);
    return versions() - 1;
  }
};

}
