#pragma once

#include <bit>
#include <vector>

namespace blueberry {

template <class T>
class FenwickTree {
 public:
  explicit FenwickTree(int n) : n_(n), data_(n) {}

  explicit FenwickTree(const std::vector<T>& values)
      : n_(static_cast<int>(values.size())), data_(values) {
    for (int i = 0; i < n_; ++i) {
      const int parent = i | (i + 1);
      if (parent < n_) data_[parent] += data_[i];
    }
  }

  void add(int index, const T& value) {
    for (int i = index + 1; i <= n_; i += i & -i) data_[i - 1] += value;
  }

  T prefix_sum(int right) const {
    T result{};
    for (int i = right; i > 0; i &= i - 1) result += data_[i - 1];
    return result;
  }

  T pref(int right) const { return prefix_sum(right); }

  T sum(int left, int right) const {
    return prefix_sum(right) - prefix_sum(left);
  }

  T get(int index) const {
    int right = index + 1;
    T result = data_[right - 1];
    const int left = right & (right - 1);
    for (--right; right != left; right &= right - 1) result = result - data_[right - 1];
    return result;
  }

  int size() const { return n_; }

  int lower_bound(const T& target) const {
    if (!(T{} < target)) return 0;
    int index = 0;
    T current{};
    int step = static_cast<int>(std::bit_floor(static_cast<unsigned>(n_)));
    for (; step > 0; step >>= 1) {
      const int next = index + step;
      if (next <= n_ && current + data_[next - 1] < target) {
        index = next;
        current += data_[next - 1];
      }
    }
    return index == n_ ? n_ : index + 1;
  }

 private:
  int n_;
  std::vector<T> data_;
};

}
