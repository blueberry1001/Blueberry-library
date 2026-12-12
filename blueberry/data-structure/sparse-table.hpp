#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <utility>
#include <vector>

namespace blueberry {

template <class T, class Op>
class SparseTable {
 public:
  SparseTable(const std::vector<T>& values, Op op)
      : n_(static_cast<int>(values.size())), op_(std::move(op)) {
    const int levels = std::bit_width(static_cast<unsigned>(n_));
    offsets_.resize(levels + 1);
    for (int level = 0; level < levels; ++level) {
      const int length = 1 << level;
      offsets_[level].second = offsets_[level].first + 1 - length;
      offsets_[level + 1].first = offsets_[level].second + n_;
    }
    table_.resize(offsets_.back().first);
    std::copy(values.begin(), values.end(), table_.begin());
    for (int level = 1; level < levels; ++level) {
      const int length = 1 << level;
      const auto prev = offsets_[level - 1].first, row = offsets_[level].first;
      for (int left = 0; left <= n_ - length; ++left)
        table_[row + left] = op_(table_[prev + left], table_[prev + left + length / 2]);
    }
  }

  T prod(int left, int right) const {
    const int level = std::bit_width(static_cast<unsigned>(right - left)) - 1;
    const auto [begin, end] = offsets_[level];
    return op_(table_[begin + left], table_[end + right - 1]);
  }

  T product(int left, int right) const { return prod(left, right); }

  int size() const { return n_; }

 private:
  int n_;
  Op op_;
  std::vector<std::pair<std::size_t, std::size_t>> offsets_;
  std::vector<T> table_;
};

}
