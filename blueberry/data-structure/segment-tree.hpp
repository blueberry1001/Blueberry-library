#pragma once

#include <bit>
#include <utility>
#include <vector>

namespace blueberry {
template <class S, class Op>
class SegmentTree {
 public:
  SegmentTree(int n, Op op, S identity)
      : n_(n), op_(std::move(op)), identity_(std::move(identity)) {
    initialize();
  }

  SegmentTree(const std::vector<S>& values, Op op, S identity)
      : n_(static_cast<int>(values.size())),
        op_(std::move(op)),
        identity_(std::move(identity)) {
    initialize();
    for (int i = 0; i < n_; ++i) data_[size_ + i] = values[i];
    for (int i = size_ - 1; i > 0; --i) update(i);
  }

  void set(int index, const S& value) {
    int node = index + size_;
    data_[node] = value;
    while ((node >>= 1) > 0) update(node);
  }

  const S& get(int index) const {
    return data_[index + size_];
  }

  S product(int left, int right) const {
    S left_result = identity_;
    S right_result = identity_;
    unsigned l = size_ + left, r = size_ + right;
    for (; (l & -l) <= r - l; l += l & -l)
      left_result = op_(left_result, data_[l >> std::countr_zero(l)]);
    for (; l < r; r &= r - 1)
      right_result = op_(data_[(r >> std::countr_zero(r)) - 1], right_result);
    return op_(left_result, right_result);
  }

  S prod(int left, int right) const { return product(left, right); }

  const S& all_product() const { return data_[1]; }

  const S& all_prod() const { return all_product(); }

  int size() const { return n_; }

 private:
  void initialize() {
    size_ = 1;
    while (size_ < n_) size_ <<= 1;
    data_.assign(size_ * 2, identity_);
  }

  void update(int node) { data_[node] = op_(data_[node * 2], data_[node * 2 + 1]); }

  int n_;
  int size_ = 1;
  [[no_unique_address]] Op op_;
  S identity_;
  std::vector<S> data_;
};

}
