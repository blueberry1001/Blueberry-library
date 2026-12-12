#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <type_traits>
#include <vector>

#include "blueberry/data-structure/fenwick-tree.hpp"

namespace blueberry {

template <class Value, class Weight = long long>
class WeightedWaveletMatrix {
  struct Level {
    std::vector<std::uint64_t> bits;
    std::vector<int> prefix;
    int zeros = 0;
    FenwickTree<Weight> weights{0};
    int rank(int r) const {
      return prefix[r / 64] +
             std::popcount(bits[r / 64] & ((std::uint64_t{1} << (r % 64)) - 1));
    }
  };
  int n_ = 0;
  std::vector<Value> values_;
  std::vector<Level> levels_;
  FenwickTree<Weight> total_{0};

  int lower(const Value& value) const {
    return static_cast<int>(std::lower_bound(values_.begin(), values_.end(), value) - values_.begin());
  }
  Weight less(int l, int r, int code) const {
    if (code == static_cast<int>(values_.size())) return total_.sum(l, r);
    Weight result{};
    int shift = static_cast<int>(levels_.size());
    for (const auto& level : levels_) {
      --shift;
      const int zl = l - level.rank(l), zr = r - level.rank(r);
      if ((code >> shift) & 1) {
        result += level.weights.sum(zl, zr);
        l = level.zeros + l - zl;
        r = level.zeros + r - zr;
      } else {
        l = zl;
        r = zr;
      }
    }
    return result;
  }

 public:
  WeightedWaveletMatrix() = default;

  WeightedWaveletMatrix(const std::vector<Value>& values, const std::vector<Weight>& weights)
      : values_(values) {
    n_ = static_cast<int>(values.size());
    total_ = FenwickTree<Weight>(weights);
    if (n_ == 0) return;
    std::vector<int> codes(n_), next(n_);
    if constexpr (!std::is_copy_assignable_v<Value>) {
      std::sort(values_.begin(), values_.end());
      values_.erase(std::unique(values_.begin(), values_.end()), values_.end());
      for (int i = 0; i < n_; ++i) codes[i] = lower(values[i]);
    } else {
    bool encoded = false;
    if (std::is_sorted(values.begin(), values.end())) {
      int distinct = 0;
      for (int i = 0; i < n_; ++i) {
        if (distinct == 0 || !(values_[distinct - 1] == values[i])) values_[distinct++] = values[i];
        codes[i] = distinct - 1;
      }
      values_.erase(values_.begin() + distinct, values_.end());
      encoded = true;
    }
    if constexpr (std::is_integral_v<Value> && !std::is_same_v<Value, bool> && sizeof(Value) <= 8) {
      using U = std::make_unsigned_t<Value>;
      if (!encoded && n_ >= 64) {
        auto [minimum, maximum] = std::minmax_element(values.begin(), values.end());
        U base = static_cast<U>(*minimum);
        U span = U(static_cast<U>(*maximum) - base);
        if (static_cast<std::uint64_t>(span) <= std::min<std::uint64_t>(1u << 20, std::uint64_t(n_) * 2)) {
          std::vector<int> mapping(static_cast<std::size_t>(span) + 1, -1);
          for (const auto& v : values) mapping[U(static_cast<U>(v) - base)] = 0;
          int distinct = 0;
          for (int& item : mapping) if (item == 0) item = distinct++;
          for (int i = 0; i < n_; ++i) {
            codes[i] = mapping[U(static_cast<U>(values[i]) - base)];
            values_[codes[i]] = values[i];
          }
          values_.erase(values_.begin() + distinct, values_.end());
          encoded = true;
        } else {
          int passes = 0;
          for (U width = span; width; width = U(static_cast<std::uint64_t>(width) >> 8)) ++passes;
          int sampled = std::min(n_, 256), extreme = 0;
          for (int i = 0; i < sampled; ++i) { const auto& v = values[std::size_t(i) * std::size_t(n_) / sampled]; extreme += v == *minimum || v == *maximum; }
          if ((passes <= 6 || (passes <= 8 && extreme * 2 < sampled)) && n_ >= 128 * passes) {
            std::iota(next.begin(), next.end(), 0);
            for (int shift = 0; span; shift += 8, span = U(static_cast<std::uint64_t>(span) >> 8)) {
              std::array<int, 256> offsets{};
              for (int p : next) ++offsets[(U(static_cast<U>(values[p]) - base) >> shift) & 255];
              int offset = 0;
              for (int& count : offsets) { int size = count; count = offset; offset += size; }
              for (int p : next) codes[offsets[(U(static_cast<U>(values[p]) - base) >> shift) & 255]++] = p;
              codes.swap(next);
            }
            int distinct = 0;
            for (int i : next) {
              if (distinct == 0 || !(values_[distinct - 1] == values[i])) values_[distinct++] = values[i];
              codes[i] = distinct - 1;
            }
            values_.erase(values_.begin() + distinct, values_.end());
            encoded = true;
          }
        }
      }
    }
    if (!encoded) {
      std::iota(next.begin(), next.end(), 0);
      std::sort(next.begin(), next.end(), [&](int a, int b) { return values[a] < values[b]; });
      int distinct = 0;
      for (int i : next) {
        if (distinct == 0 || !(values_[distinct - 1] == values[i])) values_[distinct++] = values[i];
        codes[i] = distinct - 1;
      }
      values_.erase(values_.begin() + distinct, values_.end());
    }
    }
    const int height = std::bit_width(static_cast<unsigned>(values_.size() - 1));
    if (height == 0) return;
    std::vector<Weight> current(weights), next_weights(n_);
    levels_.resize(height);
    for (int h = 0; h < height; ++h) {
      auto& level = levels_[h];
      const int shift = height - 1 - h;
      const int blocks = n_ / 64 + 1;
      level.bits.resize(blocks);
      level.prefix.resize(blocks);
      int ones = 0;
      for (int b = 0; b < blocks; ++b) {
        const int start = b * 64, length = std::min(64, n_ - start);
        std::uint64_t bits = 0;
        const auto first = codes.begin() + start;
        if (length == 64 && std::equal(first, first + 63, first + 1)) {
          bits = ((codes[start] >> shift) & 1) ? ~std::uint64_t{} : 0;
        } else {
          for (int j = length; j-- > 0;) bits = (bits << 1) | ((codes[start + j] >> shift) & 1);
        }
        level.bits[b] = bits;
        level.prefix[b] = ones;
        ones += std::popcount(bits);
      }
      level.zeros = n_ - ones;
      if (shift == 0) {
        int zero = 0;
        for (int i = 0; i < n_; ++i) {
          next_weights[zero] = current[i];
          zero += 1 - (codes[i] & 1);
        }
        next_weights.resize(level.zeros);
        level.weights = FenwickTree<Weight>(next_weights);
        break;
      }
      int zero = 0, one = level.zeros;
      for (int b = 0; b < blocks; ++b) {
        const int start = b * 64, length = std::min(64, n_ - start);
        const auto bits = level.bits[b];
        if (bits == 0 || ~bits == 0) {
          int& pos = bits ? one : zero;
          std::copy_n(codes.begin() + start, length, next.begin() + pos);
          std::copy_n(current.begin() + start, length, next_weights.begin() + pos);
          pos += length;
          continue;
        }
        for (int j = 0; j < length; ++j) {
          const int bit = (bits >> j) & 1;
          const int p = bit ? one : zero;
          next[p] = codes[start + j];
          next_weights[p] = current[start + j];
          zero += 1 - bit;
          one += bit;
        }
      }
      level.weights = FenwickTree<Weight>(
          std::vector<Weight>(next_weights.cbegin(), next_weights.cbegin() + level.zeros));
      codes.swap(next);
      current.swap(next_weights);
    }
  }

  int size() const { return n_; }

  void add(int p, const Weight& delta) {
    total_.add(p, delta);
    for (auto& level : levels_) {
      const bool one = (level.bits[p / 64] >> (p % 64)) & 1;
      const int rank = level.rank(p);
      p = one ? level.zeros + rank : p - rank;
      if (!one) level.weights.add(p, delta);
    }
  }

  Weight sum(int l, int r) const { return total_.sum(l, r); }
  Weight sum(int l, int r, const Value& upper) const {
    return less(l, r, lower(upper));
  }
  Weight sum(int l, int r, const Value& low, const Value& upper) const {
    if constexpr (std::is_integral_v<Weight> && std::is_signed_v<Weight> && sizeof(Weight) <= 8) {
      using U = std::make_unsigned_t<Weight>;
      const int lo = lower(low), hi = lower(upper);
      if (lo == hi) return Weight{};
      if (hi == static_cast<int>(values_.size())) return total_.sum(l, r) - less(l, r, lo);
      const int height = static_cast<int>(levels_.size());
      int first = 0;
      while (first < height && ((lo ^ hi) >> (height - 1 - first)) == 0) {
        const auto& level = levels_[first];
        const int zl = l - level.rank(l), zr = r - level.rank(r);
        if ((lo >> (height - 1 - first)) & 1) {
          l += level.zeros - zl; r += level.zeros - zr;
        } else { l = zl; r = zr; }
        ++first;
      }
      auto suffix = [&](int code) {
        int left = l, right = r;
        U result{};
        for (int h = first; h < height; ++h) {
          const auto& level = levels_[h];
          const int zl = left - level.rank(left), zr = right - level.rank(right);
          if ((code >> (height - 1 - h)) & 1) {
            result += static_cast<U>(level.weights.sum(zl, zr));
            left += level.zeros - zl; right += level.zeros - zr;
          } else { left = zl; right = zr; }
        }
        return result;
      };
      return static_cast<Weight>(static_cast<U>(suffix(hi) - suffix(lo)));
    } else return less(l, r, lower(upper)) - less(l, r, lower(low));
  }
};

}
