#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <type_traits>
#include <vector>

namespace blueberry {

template <class T>
class FenwickTree {
 public:
  explicit FenwickTree(int n) : n_(n), data_(pos(n)) {}

  explicit FenwickTree(const std::vector<T>& values)
      : n_(static_cast<int>(values.size())), data_(pack(values)) {
    std::size_t start = 0;
    for (; start + block <= values.size(); start += block) {
      const auto offset = pos(start);
      for (std::size_t i = 0; i + 1 < block; ++i)
        data_[offset + (i | (i + 1))] += data_[offset + i];
      const auto last = start + block - 1, parent = last | (last + 1);
      if (parent < values.size()) data_[pos(parent)] += data_[offset + block - 1];
    }
    const auto offset = pos(start), tail = values.size() - start;
    for (std::size_t i = 0; i < tail; ++i) {
      const auto parent = i | (i + 1);
      if (parent < tail) data_[offset + parent] += data_[offset + i];
    }
  }

  void add(int index, const T& value) {
    for (std::size_t i = index; i < static_cast<std::size_t>(n_); i |= i + 1) data_[pos(i)] += value;
  }

  T prefix_sum(int right) const {
    T result{};
    for (std::size_t i = right; i > 0; i &= i - 1) result += data_[pos(i - 1)];
    return result;
  }

  T pref(int right) const { return prefix_sum(right); }

  T sum(int left, int right) const {
    return prefix_sum(right) - prefix_sum(left);
  }

  T get(int index) const {
    std::size_t right = index + 1;
    T result = data_[pos(right - 1)];
    const std::size_t left = right & (right - 1);
    for (--right; right != left; right &= right - 1) result = result - data_[pos(right - 1)];
    return result;
  }

  int size() const { return n_; }

  int lower_bound(const T& target) const {
    if (!(T{} < target)) return 0;
    int index = 0;
    T current{};
    int step = static_cast<int>(std::bit_floor(static_cast<unsigned>(n_)));
    for (; step >= static_cast<int>(block); step >>= 1) {
      const int next = index + step;
      if (next <= n_ && current + data_[pos(next - 1)] < target) {
        index = next;
        current += data_[pos(next - 1)];
      }
    }
    const auto first = data_.cbegin() + (pos(index) - index);
    for (; step; step >>= 1) {
      const int next = index + step;
      if (next <= n_ && current + first[next - 1] < target) {
        index = next;
        current += first[next - 1];
      }
    }
    return index == n_ ? n_ : index + 1;
  }

 private:
  static constexpr std::size_t block = 4096;
  static std::size_t pos(std::size_t i) {
    if constexpr (std::is_arithmetic_v<T>) return i + i / block;
    return i;
  }
  static std::vector<T> pack(const std::vector<T>& values) {
    if constexpr (!std::is_arithmetic_v<T>) return values;
    else {
      if (values.size() <= block) return values;
      std::vector<T> data;
      data.reserve(pos(values.size()));
      for (std::size_t i = 0; i < values.size(); i += block) {
        if (i) data.emplace_back();
        data.insert(data.end(), values.begin() + i, values.begin() + std::min(values.size(), i + block));
      }
      return data;
    }
  }
  int n_;
  std::vector<T> data_;
};

}
