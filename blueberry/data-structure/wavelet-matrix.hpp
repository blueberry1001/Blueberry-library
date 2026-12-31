#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <numeric>
#include <optional>
#include <type_traits>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define BLUEBERRY_WM_X86 1
#else
#define BLUEBERRY_WM_X86 0
#endif

namespace blueberry {

template <class T>
class WaveletMatrix {
  static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool>);

  struct RankBlock {
    std::uint64_t bits = 0;
    int prefix = 0;
  };
  struct Block {
    std::uint64_t bits = 0;
    std::uint32_t before = 0;
  };

  int n_ = 0;
  int height_ = 0;
  int stride_ = 0;
  int mode_ = detect_mode();
  bool direct_ = false;
  std::size_t dense_span_ = 0;
  std::vector<RankBlock> dense_;
  std::vector<int> small_;
  std::vector<T> values_;
  std::vector<Block> blocks_;
  std::vector<int> zeros_;

  static int detect_mode() {
#if BLUEBERRY_WM_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    if (__builtin_cpu_supports("bmi2") && __builtin_cpu_supports("popcnt")) return 2;
    if (__builtin_cpu_supports("popcnt")) return 1;
#endif
    return 0;
  }
  static bool avx2_available() {
#if BLUEBERRY_WM_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    return __builtin_cpu_supports("avx2");
#else
    return false;
#endif
  }
#if BLUEBERRY_WM_X86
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
#if BLUEBERRY_WM_X86
    if constexpr (Mode == 2) return static_cast<int>(b.before) + masked_popcount_bmi2(b.bits, idx);
    if constexpr (Mode == 1) return static_cast<int>(b.before) + masked_popcount_popcnt(b.bits, idx);
#endif
    return static_cast<int>(b.before) + std::popcount(b.bits & ((std::uint64_t{1} << idx) - 1));
  }

  int lower(const T& x) const {
    if (direct_ || !dense_.empty() || !small_.empty()) {
      if (x < values_.front()) return 0;
      using U = std::make_unsigned_t<T>;
      U d = U(U(x) - U(values_.front()));
      if (direct_) return d >= values_.size() ? static_cast<int>(values_.size()) : static_cast<int>(d);
      if (d > dense_span_) return static_cast<int>(values_.size());
      if (!small_.empty()) return small_[static_cast<std::size_t>(d)];
      const auto& block = dense_[static_cast<std::size_t>(d) / 64];
      return block.prefix + std::popcount(block.bits & ((std::uint64_t{1} << (static_cast<std::size_t>(d) % 64)) - 1));
    }
    return static_cast<int>(std::lower_bound(values_.begin(), values_.end(), x) - values_.begin());
  }

  template <int Mode>
  int count_less_impl(int l, int r, int code, int first = 0) const {
    if (code == static_cast<int>(values_.size())) return r - l;
    int answer = 0;
    for (int h = first; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int ones_l = rank_at<Mode>(row, l), ones_r = rank_at<Mode>(row, r);
      if ((code >> (height_ - 1 - h)) & 1) {
        answer += (r - l) - (ones_r - ones_l);
        l = zeros_[h] + ones_l;
        r = zeros_[h] + ones_r;
      } else {
        l -= ones_l;
        r -= ones_r;
      }
    }
    return answer;
  }

  template <int Mode>
  T get_impl(int p) const {
    int code = 0;
    for (int h = 0; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int bit = static_cast<int>((row[p >> 6].bits >> (p & 63)) & 1);
      code = (code << 1) | bit;
      const int ones = rank_at<Mode>(row, p);
      p = bit ? zeros_[h] + ones : p - ones;
    }
    return values_[code];
  }

  template <int Mode>
  T kth_impl(int l, int r, int k) const {
    int code = 0;
    for (int h = 0; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int a = rank_at<Mode>(row, l), b = rank_at<Mode>(row, r);
      const int z = (r - b) - (l - a), mask = -int(k >= z);
      l = ((l - a) & ~mask) | ((zeros_[h] + a) & mask);
      r = ((r - b) & ~mask) | ((zeros_[h] + b) & mask);
      k -= z & mask;
      code = (code << 1) | (mask & 1);
    }
    return values_[code];
  }

  template <int Mode>
  int count_impl(int l, int r, const T& x) const {
    const int code = lower(x);
    if (code == static_cast<int>(values_.size()) || values_[code] != x) return 0;
    for (int h = 0; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int ones_l = rank_at<Mode>(row, l), ones_r = rank_at<Mode>(row, r);
      if ((code >> (height_ - 1 - h)) & 1) {
        l = zeros_[h] + ones_l;
        r = zeros_[h] + ones_r;
      } else {
        l -= ones_l;
        r -= ones_r;
      }
    }
    return r - l;
  }

  template <int Mode>
  int range_freq_impl(int l, int r, const T& lower_value, const T& upper) const {
    if (lower_value == upper) return 0;
    const int lo = lower(lower_value), hi = lower(upper);
    if (lo == hi) return 0;
    if (hi == static_cast<int>(values_.size())) return r - l - count_less_impl<Mode>(l, r, lo);
    int first = 0;
    while (first < height_ && ((lo ^ hi) >> (height_ - 1 - first)) == 0) {
      const Block* row = blocks_.data() + std::size_t(first) * stride_;
      const int ones_l = rank_at<Mode>(row, l), ones_r = rank_at<Mode>(row, r);
      if ((lo >> (height_ - 1 - first)) & 1) { l = zeros_[first] + ones_l; r = zeros_[first] + ones_r; }
      else { l -= ones_l; r -= ones_r; }
      ++first;
    }
    const Block* row = blocks_.data() + std::size_t(first) * stride_;
    const int ones_l = rank_at<Mode>(row, l), ones_r = rank_at<Mode>(row, r);
    const int zl = l - ones_l, zr = r - ones_r;
    return zr - zl - count_less_impl<Mode>(zl, zr, lo, first + 1)
         + count_less_impl<Mode>(zeros_[first] + ones_l, zeros_[first] + ones_r, hi, first + 1);
  }

 public:
  WaveletMatrix() = default;

  explicit WaveletMatrix(const std::vector<T>& a) : values_(a) {
    n_ = static_cast<int>(a.size());
    if (n_ == 0) return;
    std::vector<int> current(n_), next(n_);
    bool encoded = false;
    if (std::is_sorted(a.begin(), a.end())) {
      int distinct = 0;
      for (int i = 0; i < n_; ++i) {
        if (distinct == 0 || values_[distinct - 1] != a[i]) values_[distinct++] = a[i];
        current[i] = distinct - 1;
      }
      values_.resize(distinct);
      encoded = true;
    }
    if (!encoded) {
      std::iota(next.begin(), next.end(), 0);
      using U = std::make_unsigned_t<T>;
      U base = 0, remaining = 0;
      int passes = 0;
      if (n_ >= 64) {
        const auto [minimum, maximum] = std::minmax_element(a.begin(), a.end());
        base = static_cast<U>(*minimum);
        remaining = U(static_cast<U>(*maximum) - base);
        if constexpr (sizeof(T) <= 8) {
          if (static_cast<std::uint64_t>(remaining) <= std::min<std::uint64_t>(1u << 20, std::uint64_t(n_) * 8)) {
            const std::size_t span = static_cast<std::size_t>(remaining);
            std::vector<RankBlock> mapping(span / 64 + 1);
            for (const auto& value : a) {
              const std::size_t d = U(static_cast<U>(value) - base);
              mapping[d / 64].bits |= std::uint64_t{1} << (d % 64);
            }
            int distinct = 0;
            for (auto& block : mapping) { block.prefix = distinct; distinct += std::popcount(block.bits); }
            for (int i = 0; i < n_; ++i) {
              const std::size_t d = U(static_cast<U>(a[i]) - base);
              const auto& block = mapping[d / 64];
              current[i] = block.prefix + std::popcount(block.bits & ((std::uint64_t{1} << (d % 64)) - 1));
              values_[current[i]] = a[i];
            }
            values_.resize(distinct);
            if (static_cast<std::size_t>(distinct) != span + 1) {
              dense_span_ = span;
              if (distinct <= 4096) {
                std::vector<int> table(span + 1);
                std::size_t start = 0;
                int rank = 0;
                for (T value : values_) {
                  const std::size_t end = U(static_cast<U>(value) - base);
                  std::fill(table.begin() + start, table.begin() + end + 1, rank++);
                  start = end + 1;
                }
                small_.swap(table);
              } else dense_.swap(mapping);
            }
            encoded = true;
          }
        }
        for (U width = remaining; width; width = U(width / 256)) ++passes;
        if constexpr (sizeof(T) <= 8) if (!encoded && passes > 6) {
          int sampled = std::min(n_, 256), extreme = 0;
          for (int i = 0; i < sampled; ++i) {
            const T& value = a[std::size_t(i) * std::size_t(n_) / sampled];
            extreme += value == *minimum || value == *maximum;
          }
          if (extreme * 2 >= sampled) passes = n_;
        }
      }
      if (!encoded) {
        const bool fits32 = [&] {
          if constexpr (sizeof(U) <= 4) return true;
          else return remaining <= static_cast<U>(std::numeric_limits<std::uint32_t>::max());
        }();
        if (n_ < 64 || n_ < 128LL * passes) {
          std::sort(next.begin(), next.end(), [&](int i, int j) { return a[i] < a[j]; });
        } else if (fits32 && n_ >= 16384) {
          std::vector<int> offsets(65536);
          for (int shift = 0; shift < 32 && remaining; shift += 16, remaining = static_cast<U>(remaining >> 16)) {
            std::fill(offsets.begin(), offsets.end(), 0);
            for (int p : next) ++offsets[(U(static_cast<U>(a[p]) - base) >> shift) & 65535];
            int offset = 0;
            for (int& count : offsets) { const int size = count; count = offset; offset += size; }
            for (int p : next) current[offsets[(U(static_cast<U>(a[p]) - base) >> shift) & 65535]++] = p;
            current.swap(next);
          }
        } else {
          for (int shift = 0; remaining; shift += 8, remaining = U(remaining / 256)) {
            std::array<int, 256> offsets{};
            for (int p : next) ++offsets[(U(static_cast<U>(a[p]) - base) >> shift) & 255];
            int offset = 0;
            for (int& count : offsets) { const int size = count; count = offset; offset += size; }
            for (int p : next) current[offsets[(U(static_cast<U>(a[p]) - base) >> shift) & 255]++] = p;
            current.swap(next);
          }
        }
        int distinct = 0;
        for (int p : next) {
          if (distinct == 0 || values_[distinct - 1] != a[p]) values_[distinct++] = a[p];
          current[p] = distinct - 1;
        }
        values_.resize(distinct);
      }
    }
    using DirectU = std::make_unsigned_t<T>;
    direct_ = DirectU(DirectU(values_.back()) - DirectU(values_.front())) == DirectU(values_.size() - 1);
    height_ = std::bit_width(static_cast<unsigned>(values_.size() - 1));
    stride_ = (n_ >> 6) + 1;
    blocks_.resize(std::size_t(height_) * stride_);
    zeros_.resize(height_);
    const bool use_avx2 = mode_ > 0 && avx2_available();
    std::vector<int> ones_buf(height_ > 1 ? n_ : 0);
    for (int h = 0; h < height_; ++h) {
      Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int shift = height_ - 1 - h;
      std::uint32_t ones = 0;
      for (int wb = 0; wb < stride_; ++wb) {
        const int begin = wb * 64, length = std::min(64, n_ - begin);
        std::uint64_t word = 0;
#if BLUEBERRY_WM_X86
        if (use_avx2 && length == 64) {
          word = pack64_avx2(current.data() + begin, shift);
        } else
#endif
        {
          for (int j = 0; j < length; ++j) word |= std::uint64_t((current[begin + j] >> shift) & 1) << j;
        }
        row[wb] = {word, ones};
        ones += static_cast<std::uint32_t>(std::popcount(word));
      }
      zeros_[h] = n_ - static_cast<int>(ones);
      if (!shift) break;
      int zc = 0, oc = 0;
      for (int i = 0; i < n_; ++i) {
        const int val = current[i];
        const int bit = (val >> shift) & 1;
        next[zc] = val;
        ones_buf[oc] = val;
        zc += bit ^ 1;
        oc += bit;
      }
      if (oc > 0) std::memcpy(next.data() + zc, ones_buf.data(), static_cast<std::size_t>(oc) * sizeof(int));
      current.swap(next);
    }
  }

  int size() const { return n_; }

  T get(int p) const {
    if (mode_ == 2) return get_impl<2>(p);
    if (mode_ == 1) return get_impl<1>(p);
    return get_impl<0>(p);
  }
  T kth_smallest(int l, int r, int k) const {
    if (mode_ == 2) return kth_impl<2>(l, r, k);
    if (mode_ == 1) return kth_impl<1>(l, r, k);
    return kth_impl<0>(l, r, k);
  }
  T kth_largest(int l, int r, int k) const {
    return kth_smallest(l, r, r - l - 1 - k);
  }
  int count(int l, int r, const T& x) const {
    if (mode_ == 2) return count_impl<2>(l, r, x);
    if (mode_ == 1) return count_impl<1>(l, r, x);
    return count_impl<0>(l, r, x);
  }
  int range_freq(int l, int r, const T& upper) const {
    const int code = lower(upper);
    if (mode_ == 2) return count_less_impl<2>(l, r, code);
    if (mode_ == 1) return count_less_impl<1>(l, r, code);
    return count_less_impl<0>(l, r, code);
  }
  int range_freq(int l, int r, const T& lower_value, const T& upper) const {
    if (mode_ == 2) return range_freq_impl<2>(l, r, lower_value, upper);
    if (mode_ == 1) return range_freq_impl<1>(l, r, lower_value, upper);
    return range_freq_impl<0>(l, r, lower_value, upper);
  }
  std::optional<T> prev_value(int l, int r, const T& upper) const {
    const int k = range_freq(l, r, upper);
    if (k == 0) return std::nullopt;
    return kth_smallest(l, r, k - 1);
  }
  std::optional<T> next_value(int l, int r, const T& lower_value) const {
    const int k = range_freq(l, r, lower_value);
    if (k == r - l) return std::nullopt;
    return kth_smallest(l, r, k);
  }
};

}  // namespace blueberry

#undef BLUEBERRY_WM_X86
