#pragma once
#include <bit>
#include <cassert>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>
#include <vector>

namespace blueberry {
template <class T, class Compare = std::less<T>>
class DoubleEndedPriorityQueue {
  std::vector<T> data_;
  Compare compare_;
  static bool min_level(std::size_t i) { return (std::bit_width(i + 1) & 1) != 0; }
  bool better(std::size_t a, std::size_t b, bool low) const {
    return low ? compare_(data_[a], data_[b]) : compare_(data_[b], data_[a]);
  }
  void climb(std::size_t i, bool low) {
    while (i >= 3) {
      std::size_t grandparent = (i - 3) / 4;
      if (!better(i, grandparent, low)) break;
      std::swap(data_[i], data_[grandparent]); i = grandparent;
    }
  }
  void descend(std::size_t i, bool low) {
    if (low) descend_level<true>(i);
    else descend_level<false>(i);
  }
  template <bool low>
  void descend_level(std::size_t i) {
    const std::size_t n = data_.size();
    const std::size_t full = n > 3 ? (n - 3) / 4 : 0;
    while (i < full) {
      const std::size_t g = 4 * i + 3;
      const std::size_t left = g + better(g + 1, g, low);
      const std::size_t right = g + 2 + better(g + 3, g + 2, low);
      const std::size_t best = better(right, left, low) ? right : left;
      if (!better(best, i, low)) return;
      const std::size_t child = 2 * i + 1;
      if (!better(best, child, low)) {
        std::swap(data_[i], data_[child]);
        return;
      }
      if (!better(best, child + 1, low)) {
        std::swap(data_[i], data_[child + 1]);
        return;
      }
      std::swap(data_[i], data_[best]);
      const std::size_t parent = (best - 1) / 2;
      if (better(parent, best, low)) std::swap(data_[parent], data_[best]);
      i = best;
    }
    if (i >= n / 2) return;
    const std::size_t child = 2 * i + 1;
    std::size_t best = i;
    if (better(child, best, low)) best = child;
    if (child + 1 < n && better(child + 1, best, low)) best = child + 1;
    if (child < n / 2)
      for (std::size_t j = 2 * child + 1; j < n; ++j)
        if (better(j, best, low)) best = j;
    if (best == i) return;
    std::swap(data_[i], data_[best]);
    if (best <= child + 1) return;
    const std::size_t parent = (best - 1) / 2;
    if (better(parent, best, low)) std::swap(data_[parent], data_[best]);
  }
  std::size_t max_index() const {
    return data_.size() == 1 ? 0 : data_.size() == 2 || compare_(data_[2], data_[1]) ? 1 : 2;
  }
  void erase_at(std::size_t i, bool low) {
    if (i + 1 != data_.size()) std::swap(data_[i], data_.back());
    data_.pop_back();
    if (i < data_.size()) descend(i, low);
  }
 public:
  explicit DoubleEndedPriorityQueue(Compare compare = {}) : compare_(std::move(compare)) {}
  explicit DoubleEndedPriorityQueue(const std::vector<T>& values, Compare compare = {})
      : data_(values), compare_(std::move(compare)) {
    for (std::size_t i = data_.size() / 2; i > 0; --i) descend(i - 1, min_level(i - 1));
  }
  DoubleEndedPriorityQueue(const DoubleEndedPriorityQueue&) = default;
  DoubleEndedPriorityQueue& operator=(const DoubleEndedPriorityQueue&) = default;
  DoubleEndedPriorityQueue(DoubleEndedPriorityQueue&& other)
      noexcept(std::is_nothrow_move_constructible_v<std::vector<T>> && std::is_nothrow_move_constructible_v<Compare>)
      : data_(std::move(other.data_)), compare_(std::move(other.compare_)) { other.data_.clear(); }
  DoubleEndedPriorityQueue& operator=(DoubleEndedPriorityQueue&& other)
      noexcept(std::is_nothrow_move_assignable_v<std::vector<T>> && std::is_nothrow_move_assignable_v<Compare>) {
    if (this != &other) { compare_ = std::move(other.compare_); data_ = std::move(other.data_); other.data_.clear(); }
    return *this;
  }
  std::size_t size() const { return data_.size(); }
  bool empty() const { return data_.empty(); }
  const T& min() const { assert(!empty()); return data_[0]; }
  const T& max() const { assert(!empty()); return data_[max_index()]; }
  void push(const T& value) {
    data_.push_back(value);
    std::size_t i = data_.size() - 1;
    if (i == 0) return;
    const std::size_t parent = (i - 1) / 2;
    bool low = min_level(i);
    if (better(parent, i, low)) {
      std::swap(data_[parent], data_[i]); i = parent; low = !low;
    }
    climb(i, low);
  }
  void pop_min() { assert(!empty()); erase_at(0, true); }
  void pop_max() { assert(!empty()); erase_at(max_index(), false); }
  void clear() { data_.clear(); }
  void reserve(std::size_t capacity) { data_.reserve(capacity); }
};
}
