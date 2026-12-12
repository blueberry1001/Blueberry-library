#pragma once

#include <algorithm>
#include <cassert>
#include <iterator>
#include <utility>
#include <vector>

namespace blueberry {

template <class T, class Coord = long long>
class OfflineFenwickTree2D {
 public:
  explicit OfflineFenwickTree2D(std::vector<std::pair<Coord, Coord>> points)
      : points_(std::move(points)) {
    std::sort(points_.begin(), points_.end());
    points_.erase(std::unique(points_.begin(), points_.end()), points_.end());
    if (points_.capacity() != points_.size())
      std::vector<std::pair<Coord, Coord>>(points_).swap(points_);
    for (const auto& [x, y] : points_)
      if (xs_.empty() || xs_.back() != x) xs_.push_back(x);
    const int n = static_cast<int>(xs_.size());
    ys_.resize(n + 1);
    auto point = points_.begin();
    for (int i = 1; i <= n; ++i)
      for (; point != points_.end() && point->first == xs_[i - 1]; ++point)
        ys_[i].push_back(point->second);
    for (int step = 1; step <= n / 2; step *= 2) {
      for (int i = 2 * step; i <= n; i += 2 * step) {
        const auto& left = ys_[i - step];
        auto& right = ys_[i];
        std::vector<Coord> merged;
        merged.reserve(left.size() + right.size());
        std::set_union(left.begin(), left.end(), right.begin(), right.end(), std::back_inserter(merged));
        right.swap(merged);
      }
    }
    data_.resize(n + 1);
    for (int i = 1; i <= n; ++i) data_[i].resize(ys_[i].size() + 1);
  }

  int size() const { return static_cast<int>(points_.size()); }

  void add(Coord x, Coord y, const T& value) {
    assert(std::binary_search(points_.begin(), points_.end(), std::make_pair(x, y)));
    const int n = static_cast<int>(xs_.size());
    for (int i = x_index(x) + 1; i <= n; i += i & -i) {
      const int m = static_cast<int>(ys_[i].size());
      for (int j = y_index(i, y) + 1; j <= m; j += j & -j) data_[i][j] += value;
    }
  }

  T pref(Coord x, Coord y) const { return prefix(x_index(x), y); }

  T sum(Coord left, Coord down, Coord right, Coord up) const {
    assert(!(right < left) && !(up < down));
    if (left == right || down == up) return T{};
    const int l = x_index(left), r = x_index(right);
    return prefix(r, up) - prefix(l, up) - prefix(r, down) + prefix(l, down);
  }

 private:
  T prefix(int i, const Coord& y) const {
    T result{};
    for (; i > 0; i -= i & -i)
      for (int j = y_index(i, y); j > 0; j -= j & -j) result += data_[i][j];
    return result;
  }
  int x_index(const Coord& x) const {
    return static_cast<int>(std::lower_bound(xs_.begin(), xs_.end(), x) - xs_.begin());
  }
  int y_index(int i, const Coord& y) const {
    return static_cast<int>(std::lower_bound(ys_[i].begin(), ys_[i].end(), y) - ys_[i].begin());
  }

  std::vector<std::pair<Coord, Coord>> points_;
  std::vector<Coord> xs_;
  std::vector<std::vector<Coord>> ys_;
  std::vector<std::vector<T>> data_;
};

}
