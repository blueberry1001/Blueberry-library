#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <numeric>
#include <type_traits>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define BLUEBERRY_WWM_X86 1
#else
#define BLUEBERRY_WWM_X86 0
#endif

namespace blueberry {

template <class Value, class Weight = long long>
class WeightedWaveletMatrix {
  static constexpr bool use_unsigned_w =
      std::is_integral_v<Weight> && std::is_signed_v<Weight> && sizeof(Weight) <= 8;
  template <class U, bool> struct WAccType { using type = U; };
  template <class U> struct WAccType<U, true> { using type = std::make_unsigned_t<U>; };
  using WAcc = typename WAccType<Weight, use_unsigned_w>::type;

  struct Block {
    std::uint64_t bits = 0;
    std::uint32_t before = 0;
  };

  struct FlatFenwick {
    std::vector<WAcc> data;
    int n = 0;
    FlatFenwick() = default;
    template <class It>
    FlatFenwick(It first, int sz) : data(sz), n(sz) {
      for (int i = 0; i < sz; ++i) {
        data[i] += static_cast<WAcc>(first[i]);
        const int j = i + ((i + 1) & -(i + 1));
        if (j < sz) data[j] += data[i];
      }
    }
    void add(int p, const Weight& delta) {
      const WAcc x = static_cast<WAcc>(delta);
      for (int i = p + 1; i <= n; i += i & -i) data[i - 1] += x;
    }
    WAcc pref(int r) const {
      WAcc res{};
      for (; r > 0; r -= r & -r) res += data[r - 1];
      return res;
    }
    WAcc sum(int l, int r) const {
      if (l == r) return WAcc{};
      WAcc a{}, b{};
      while (l != r) {
        if (l < r) { a += data[r - 1]; r -= r & -r; }
        else { b += data[l - 1]; l -= l & -l; }
      }
      return a - b;
    }
  };

  using WTree = FlatFenwick;

  int n_ = 0, height_ = 0, stride_ = 0;
  int mode_ = detect_mode();
  std::vector<Value> values_;
  std::vector<Block> blocks_;
  std::vector<int> zeros_;
  std::vector<WTree> trees_;
  WTree total_;

  static int detect_mode() {
#if BLUEBERRY_WWM_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    if (__builtin_cpu_supports("bmi2") && __builtin_cpu_supports("popcnt")) return 2;
    if (__builtin_cpu_supports("popcnt")) return 1;
#endif
    return 0;
  }
  static bool avx2_available() {
#if BLUEBERRY_WWM_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    return __builtin_cpu_supports("avx2");
#else
    return false;
#endif
  }
#if BLUEBERRY_WWM_X86
  static inline int masked_popcount_bmi2(std::uint64_t bits, int idx) {
    std::uint64_t masked, result;
    const std::uint64_t k = static_cast<std::uint64_t>(idx);
    __asm__("bzhi{q %2, %1, %0| %0, %1, %2}" : "=r"(masked) : "r"(bits), "r"(k) : "cc");
    __asm__("popcnt{q %1, %0| %0, %1}" : "=r"(result) : "r"(masked) : "cc");
    return static_cast<int>(result);
  }
  static inline int masked_popcount_popcnt(std::uint64_t bits, int idx) {
    const std::uint64_t masked = bits & ((std::uint64_t{1} << idx) - 1);
    std::uint64_t result;
    __asm__("popcnt{q %1, %0| %0, %1}" : "=r"(result) : "r"(masked) : "cc");
    return static_cast<int>(result);
  }
  __attribute__((target("avx2"))) static std::uint64_t pack64_avx2(const int* src, int shift) {
    const int lsh = 31 - shift;
    std::uint64_t w = 0;
#pragma GCC unroll 8
    for (int i = 0; i < 64; i += 8) {
      const __m256i v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + i));
      w |= static_cast<std::uint64_t>(static_cast<unsigned>(_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_slli_epi32(v, lsh))))) << i;
    }
    return w;
  }
#endif
  template <int Mode>
  static int rank_at(const Block* row, int r) {
    const auto& b = row[r >> 6];
    const int idx = r & 63;
#if BLUEBERRY_WWM_X86
    if constexpr (Mode == 2) return static_cast<int>(b.before) + masked_popcount_bmi2(b.bits, idx);
    if constexpr (Mode == 1) return static_cast<int>(b.before) + masked_popcount_popcnt(b.bits, idx);
#endif
    return static_cast<int>(b.before) + std::popcount(b.bits & ((std::uint64_t{1} << idx) - 1));
  }

  int lower(const Value& value) const {
    return static_cast<int>(std::lower_bound(values_.begin(), values_.end(), value) - values_.begin());
  }

  template <int Mode>
  WAcc less_impl(int l, int r, int code) const {
    if (l == r) return WAcc{};
    if (code == static_cast<int>(values_.size())) return total_.sum(l, r);
    WAcc result{};
    for (int h = 0; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int zl = l - rank_at<Mode>(row, l), zr = r - rank_at<Mode>(row, r);
      if ((code >> (height_ - 1 - h)) & 1) {
        if (zl < zr) result += trees_[h].sum(zl, zr);
        l = zeros_[h] + l - zl;
        r = zeros_[h] + r - zr;
        if (l == r) break;
      } else {
        l = zl;
        r = zr;
        if (l == r) break;
      }
    }
    return result;
  }

  template <int Mode>
  Weight sum_range_impl(int l, int r, const Value& low, const Value& upper) const {
    if (l == r) return Weight{};
    const int lo = lower(low), hi = lower(upper);
    if (lo == hi) return Weight{};
    if constexpr (use_unsigned_w) {
      if (hi == static_cast<int>(values_.size())) return static_cast<Weight>(total_.sum(l, r) - less_impl<Mode>(l, r, lo));
      int first = 0;
      while (first < height_ && ((lo ^ hi) >> (height_ - 1 - first)) == 0) {
        const Block* row = blocks_.data() + std::size_t(first) * stride_;
        const int zl = l - rank_at<Mode>(row, l), zr = r - rank_at<Mode>(row, r);
        if ((lo >> (height_ - 1 - first)) & 1) { l += zeros_[first] - zl; r += zeros_[first] - zr; }
        else { l = zl; r = zr; }
        if (l == r) return Weight{};
        ++first;
      }
      auto suffix = [&](int code) {
        int left = l, right = r;
        WAcc res{};
        for (int h = first; h < height_; ++h) {
          const Block* row = blocks_.data() + std::size_t(h) * stride_;
          const int zl = left - rank_at<Mode>(row, left), zr = right - rank_at<Mode>(row, right);
          if ((code >> (height_ - 1 - h)) & 1) {
            if (zl < zr) res += trees_[h].sum(zl, zr);
            left += zeros_[h] - zl;
            right += zeros_[h] - zr;
          } else {
            left = zl;
            right = zr;
          }
          if (left == right) break;
        }
        return res;
      };
      return static_cast<Weight>(static_cast<WAcc>(suffix(hi) - suffix(lo)));
    } else {
      return static_cast<Weight>(less_impl<Mode>(l, r, hi) - less_impl<Mode>(l, r, lo));
    }
  }

  template <int Mode>
  void add_impl(int p, const Weight& delta) {
    total_.add(p, delta);
    for (int h = 0; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const bool one = (row[p >> 6].bits >> (p & 63)) & 1;
      const int rk = rank_at<Mode>(row, p);
      p = one ? zeros_[h] + rk : p - rk;
      if (!one) trees_[h].add(p, delta);
    }
  }

 public:
  WeightedWaveletMatrix() = default;

  WeightedWaveletMatrix(const std::vector<Value>& values, const std::vector<Weight>& weights)
      : values_(values) {
    n_ = static_cast<int>(values.size());
    total_ = WTree(weights.data(), n_);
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
            for (int i = 0; i < sampled; ++i) {
              const auto& v = values[std::size_t(i) * std::size_t(n_) / sampled];
              extreme += v == *minimum || v == *maximum;
            }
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
    height_ = std::bit_width(static_cast<unsigned>(values_.size() - 1));
    if (height_ == 0) return;
    stride_ = (n_ >> 6) + 1;
    blocks_.resize(std::size_t(height_) * stride_);
    zeros_.resize(height_);
    trees_.resize(height_);
    std::vector<Weight> current(weights), next_weights(n_);
    const bool use_avx2 = mode_ > 0 && avx2_available();
    for (int h = 0; h < height_; ++h) {
      Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int shift = height_ - 1 - h;
      std::uint32_t ones = 0;
      for (int wb = 0; wb < stride_; ++wb) {
        const int begin = wb * 64, len = std::min(64, n_ - begin);
        std::uint64_t word = 0;
#if BLUEBERRY_WWM_X86
        if (use_avx2 && len == 64) {
          word = pack64_avx2(codes.data() + begin, shift);
        } else
#endif
        {
          for (int j = 0; j < len; ++j) word |= std::uint64_t((codes[begin + j] >> shift) & 1) << j;
        }
        row[wb] = {word, ones};
        ones += static_cast<std::uint32_t>(std::popcount(word));
      }
      zeros_[h] = n_ - static_cast<int>(ones);
      if (shift == 0) {
        int zero = 0;
        for (int i = 0; i < n_; ++i) {
          next_weights[zero] = current[i];
          zero += 1 - (codes[i] & 1);
        }
        trees_[h] = WTree(next_weights.data(), zeros_[h]);
        break;
      }
      int zero = 0, one = zeros_[h];
      for (int i = 0; i < n_; ++i) {
        const int c = codes[i];
        const int bit = (c >> shift) & 1;
        const int p = bit ? one : zero;
        next[p] = c;
        next_weights[p] = current[i];
        zero += 1 - bit;
        one += bit;
      }
      trees_[h] = WTree(next_weights.data(), zeros_[h]);
      codes.swap(next);
      current.swap(next_weights);
    }
  }

  int size() const { return n_; }

  void add(int p, const Weight& delta) {
    if (mode_ == 2) add_impl<2>(p, delta);
    else if (mode_ == 1) add_impl<1>(p, delta);
    else add_impl<0>(p, delta);
  }
  Weight sum(int l, int r) const { return static_cast<Weight>(total_.sum(l, r)); }
  Weight sum(int l, int r, const Value& upper) const {
    if (mode_ == 2) return static_cast<Weight>(less_impl<2>(l, r, lower(upper)));
    if (mode_ == 1) return static_cast<Weight>(less_impl<1>(l, r, lower(upper)));
    return static_cast<Weight>(less_impl<0>(l, r, lower(upper)));
  }
  Weight sum(int l, int r, const Value& low, const Value& upper) const {
    if (mode_ == 2) return sum_range_impl<2>(l, r, low, upper);
    if (mode_ == 1) return sum_range_impl<1>(l, r, low, upper);
    return sum_range_impl<0>(l, r, low, upper);
  }
};

}  // namespace blueberry

#undef BLUEBERRY_WWM_X86
