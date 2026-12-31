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
#include <utility>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define BLUEBERRY_EF_WM_X86 1
#else
#define BLUEBERRY_EF_WM_X86 0
#endif

namespace blueberry::extra_fast {

template <class T>
class WaveletMatrix {
  static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool>);

  struct Block {
    std::uint64_t bits = 0;
    std::uint32_t before = 0;
  };
  struct RankBlock {
    std::uint64_t bits = 0;
    int prefix = 0;
  };

  int n_ = 0, height_ = 0, stride_ = 0;
  int mode_ = detect_mode();
  bool direct_ = false;
  std::size_t dense_span_ = 0;
  std::vector<T> values_;
  std::vector<Block> blocks_;
  std::vector<int> zeros_;
  std::vector<RankBlock> dense_;
  std::vector<int> small_;

  static int detect_mode() {
#if BLUEBERRY_EF_WM_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    if (__builtin_cpu_supports("bmi2") && __builtin_cpu_supports("popcnt")) return 2;
    if (__builtin_cpu_supports("popcnt")) return 1;
#endif
    return 0;
  }
  static bool avx2_available() {
#if BLUEBERRY_EF_WM_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    return __builtin_cpu_supports("avx2");
#else
    return false;
#endif
  }

  template <int Mode>
  static int masked_popcount(std::uint64_t bits, int idx) {
#if BLUEBERRY_EF_WM_X86
    if constexpr (Mode == 2) {
      return masked_popcount_bmi2(bits, idx);
    } else if constexpr (Mode == 1) {
      return masked_popcount_popcnt(bits, idx);
    }
#endif
    return std::popcount(bits & ((std::uint64_t{1} << idx) - 1));
  }
#if BLUEBERRY_EF_WM_X86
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
      const __m256i s = _mm256_slli_epi32(v, lsh);
      w |= static_cast<std::uint64_t>(static_cast<unsigned>(_mm256_movemask_ps(_mm256_castsi256_ps(s)))) << i;
    }
    return w;
  }
#endif

  template <int Mode>
  static int rank(const Block* row, int p) {
    const auto& b = row[p >> 6];
    return static_cast<int>(b.before) + masked_popcount<Mode>(b.bits, p & 63);
  }

  int lower(T x) const {
    if (direct_ || !dense_.empty() || !small_.empty()) {
      if (x < values_.front()) return 0;
      using U = std::make_unsigned_t<T>;
      const U d = static_cast<U>(static_cast<U>(x) - static_cast<U>(values_.front()));
      if (direct_) return d >= values_.size() ? static_cast<int>(values_.size()) : static_cast<int>(d);
      if (d > dense_span_) return static_cast<int>(values_.size());
      if (!small_.empty()) return small_[static_cast<std::size_t>(d)];
      const auto& b = dense_[static_cast<std::size_t>(d) >> 6];
      return b.prefix + std::popcount(b.bits & ((std::uint64_t{1} << (static_cast<std::size_t>(d) & 63)) - 1));
    }
    return static_cast<int>(std::lower_bound(values_.begin(), values_.end(), x) - values_.begin());
  }

  template <int Mode>
  T get_impl(int p) const {
    int code = 0;
    for (int h = 0; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int bit = static_cast<int>((row[p >> 6].bits >> (p & 63)) & 1);
      code = (code << 1) | bit;
      const int ones = rank<Mode>(row, p);
      p = bit ? zeros_[h] + ones : p - ones;
    }
    return values_[code];
  }

  template <int Mode>
  T kth_impl(int l, int r, int k) const {
    int code = 0;
    for (int h = 0; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int a = rank<Mode>(row, l), b = rank<Mode>(row, r);
      const int z = (r - b) - (l - a), mask = -int(k >= z);
      l = ((l - a) & ~mask) | ((zeros_[h] + a) & mask);
      r = ((r - b) & ~mask) | ((zeros_[h] + b) & mask);
      k -= z & mask;
      code = (code << 1) | (mask & 1);
    }
    return values_[code];
  }

  template <int Mode, bool Less>
  int count_impl(int l, int r, int code, int first = 0) const {
    if (code == static_cast<int>(values_.size())) return Less ? r - l : 0;
    int result = 0;
    for (int h = first; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      const int a = rank<Mode>(row, l), b = rank<Mode>(row, r);
      if ((code >> (height_ - 1 - h)) & 1) {
        if constexpr (Less) result += (r - l) - (b - a);
        l = zeros_[h] + a;
        r = zeros_[h] + b;
      } else {
        l -= a;
        r -= b;
      }
    }
    return Less ? result : r - l;
  }

  template <int Mode>
  int range_freq_impl(int l, int r, T lower_value, T upper) const {
    if (lower_value == upper) return 0;
    const int lo = lower(lower_value), hi = lower(upper);
    if (lo == hi) return 0;
    if (hi == static_cast<int>(values_.size())) return r - l - count_impl<Mode, true>(l, r, lo);
    int first = 0;
    while (first < height_ && ((lo ^ hi) >> (height_ - 1 - first)) == 0) {
      const Block* row = blocks_.data() + std::size_t(first) * stride_;
      const int a = rank<Mode>(row, l), b = rank<Mode>(row, r);
      if ((lo >> (height_ - 1 - first)) & 1) { l = zeros_[first] + a; r = zeros_[first] + b; }
      else { l -= a; r -= b; }
      ++first;
    }
    const Block* row = blocks_.data() + std::size_t(first) * stride_;
    const int a = rank<Mode>(row, l), b = rank<Mode>(row, r);
    const int zl = l - a, zr = r - b;
    return zr - zl - count_impl<Mode, true>(zl, zr, lo, first + 1)
         + count_impl<Mode, true>(zeros_[first] + a, zeros_[first] + b, hi, first + 1);
  }

#if BLUEBERRY_EF_WM_X86
  __attribute__((target("avx2,bmi2,popcnt"))) std::vector<T> batch_avx2(
      const std::vector<std::array<int, 3>>& queries) const {
    constexpr std::size_t TILE = 256;
    alignas(32) int ql[TILE + 8], qr[TILE + 8], qk[TILE + 8], qc[TILE + 8];
    const std::size_t qn = queries.size();
    std::vector<T> answer(qn);
    const __m256i ones = _mm256_set1_epi32(1);
    for (std::size_t base = 0; base < qn; base += TILE) {
      const std::size_t sz = std::min(TILE, qn - base);
      const std::size_t pad = (sz + 7) & ~std::size_t(7);
      for (std::size_t j = 0; j < sz; ++j) {
        ql[j] = queries[base + j][0];
        qr[j] = queries[base + j][1];
        qk[j] = queries[base + j][2];
        qc[j] = 0;
      }
      for (std::size_t j = sz; j < pad; ++j) ql[j] = qr[j] = qk[j] = qc[j] = 0;
      for (int h = 0; h < height_; ++h) {
        const Block* row = blocks_.data() + std::size_t(h) * stride_;
        const __m256i vz = _mm256_set1_epi32(zeros_[h]);
        for (std::size_t j = 0; j < pad; j += 8) {
          alignas(32) int rla[8], rra[8];
#pragma GCC unroll 8
          for (int t = 0; t < 8; ++t) {
            rla[t] = rank<2>(row, ql[j + t]);
            rra[t] = rank<2>(row, qr[j + t]);
          }
          const __m256i l = _mm256_load_si256(reinterpret_cast<const __m256i*>(ql + j));
          const __m256i r = _mm256_load_si256(reinterpret_cast<const __m256i*>(qr + j));
          const __m256i k = _mm256_load_si256(reinterpret_cast<const __m256i*>(qk + j));
          const __m256i c = _mm256_load_si256(reinterpret_cast<const __m256i*>(qc + j));
          const __m256i rl = _mm256_load_si256(reinterpret_cast<const __m256i*>(rla));
          const __m256i rr = _mm256_load_si256(reinterpret_cast<const __m256i*>(rra));
          const __m256i l0 = _mm256_sub_epi32(l, rl);
          const __m256i r0 = _mm256_sub_epi32(r, rr);
          const __m256i z = _mm256_sub_epi32(r0, l0);
          const __m256i stay = _mm256_cmpgt_epi32(z, k);
          _mm256_store_si256(reinterpret_cast<__m256i*>(qk + j),
                             _mm256_sub_epi32(k, _mm256_andnot_si256(stay, z)));
          _mm256_store_si256(reinterpret_cast<__m256i*>(ql + j),
                             _mm256_blendv_epi8(_mm256_add_epi32(vz, rl), l0, stay));
          _mm256_store_si256(reinterpret_cast<__m256i*>(qr + j),
                             _mm256_blendv_epi8(_mm256_add_epi32(vz, rr), r0, stay));
          _mm256_store_si256(reinterpret_cast<__m256i*>(qc + j),
                             _mm256_or_si256(_mm256_slli_epi32(c, 1), _mm256_andnot_si256(stay, ones)));
        }
      }
      for (std::size_t j = 0; j < sz; ++j) answer[base + j] = values_[qc[j]];
    }
    return answer;
  }
#endif

  template <int Mode>
  std::vector<T> batch_impl(std::vector<std::array<int, 3>> q) const {
    std::vector<int> codes(q.size());
    for (int h = 0; h < height_; ++h) {
      const Block* row = blocks_.data() + std::size_t(h) * stride_;
      for (std::size_t i = 0; i < q.size(); ++i) {
        auto& [l, r, k] = q[i];
        const int a = rank<Mode>(row, l), b = rank<Mode>(row, r);
        const int z = (r - b) - (l - a), mask = -int(k >= z);
        l = ((l - a) & ~mask) | ((zeros_[h] + a) & mask);
        r = ((r - b) & ~mask) | ((zeros_[h] + b) & mask);
        k -= z & mask;
        codes[i] = (codes[i] << 1) | (mask & 1);
      }
    }
    std::vector<T> answer(q.size());
    for (std::size_t i = 0; i < q.size(); ++i) answer[i] = values_[codes[i]];
    return answer;
  }

 public:
  WaveletMatrix() = default;
  explicit WaveletMatrix(const std::vector<T>& a, bool use_popcnt = true)
      : mode_(use_popcnt ? detect_mode() : 0), values_(a) {
    n_ = static_cast<int>(a.size());
    if (!n_) return;
    std::vector<int> current(n_), next(n_);
    using U = std::make_unsigned_t<T>;
    const auto [minimum, maximum] = std::minmax_element(a.begin(), a.end());
    const U base = static_cast<U>(*minimum);
    U remaining = static_cast<U>(static_cast<U>(*maximum) - base);
    int distinct = 0;
    const bool dense = [&] {
      if constexpr (sizeof(U) < sizeof(int)) return static_cast<int>(remaining) < n_;
      else return remaining < static_cast<U>(n_);
    }();
    if (dense) {
      const int width = static_cast<int>(remaining);
      std::fill_n(next.begin(), width + 1, -1);
      for (T value : a) next[static_cast<U>(static_cast<U>(value) - base)] = 0;
      for (int i = 0; i <= width; ++i) if (next[i] == 0) {
        next[i] = distinct;
        values_[distinct++] = static_cast<T>(base + static_cast<U>(i));
      }
      for (int i = 0; i < n_; ++i) current[i] = next[static_cast<U>(static_cast<U>(a[i]) - base)];
      values_.resize(distinct);
      if (static_cast<std::size_t>(distinct) != static_cast<std::size_t>(width) + 1) {
        dense_span_ = static_cast<std::size_t>(width);
        if (distinct <= 4096) {
          small_.resize(dense_span_ + 1);
          std::size_t start = 0;
          int r = 0;
          for (T val : values_) {
            const std::size_t end = static_cast<std::size_t>(static_cast<U>(static_cast<U>(val) - base));
            std::fill(small_.begin() + start, small_.begin() + end + 1, r++);
            start = end + 1;
          }
        } else {
          dense_.resize(dense_span_ / 64 + 1);
          for (T val : values_) {
            const std::size_t d = static_cast<std::size_t>(static_cast<U>(static_cast<U>(val) - base));
            dense_[d >> 6].bits |= std::uint64_t{1} << (d & 63);
          }
          int pref = 0;
          for (auto& b : dense_) { b.prefix = pref; pref += std::popcount(b.bits); }
        }
      }
    } else {
      std::iota(next.begin(), next.end(), 0);
      int passes = 0;
      for (U w = remaining; w; w = static_cast<U>(w >> 8)) ++passes;
      const bool fits32 = [&] {
        if constexpr (sizeof(U) <= 4) return true;
        else return remaining <= static_cast<U>(std::numeric_limits<std::uint32_t>::max());
      }();
      if (n_ < 64 || n_ < 128 * passes) {
        std::sort(next.begin(), next.end(), [&](int i, int j) { return a[i] < a[j]; });
      } else if (fits32 && n_ >= 16384) {
        std::vector<int> offsets(65536);
        for (int shift = 0; shift < 32 && remaining; shift += 16, remaining = static_cast<U>(remaining >> 16)) {
          std::fill(offsets.begin(), offsets.end(), 0);
          for (int p : next) ++offsets[(static_cast<U>(static_cast<U>(a[p]) - base) >> shift) & 65535];
          int off = 0;
          for (int& c : offsets) { const int sz = c; c = off; off += sz; }
          for (int p : next) current[offsets[(static_cast<U>(static_cast<U>(a[p]) - base) >> shift) & 65535]++] = p;
          current.swap(next);
        }
      } else {
        for (int shift = 0; remaining; shift += 8, remaining = static_cast<U>(remaining >> 8)) {
          std::array<int, 256> offsets{};
          for (int p : next) ++offsets[(static_cast<U>(static_cast<U>(a[p]) - base) >> shift) & 255];
          int off = 0;
          for (int& c : offsets) { const int sz = c; c = off; off += sz; }
          for (int p : next) current[offsets[(static_cast<U>(static_cast<U>(a[p]) - base) >> shift) & 255]++] = p;
          current.swap(next);
        }
      }
      for (int p : next) {
        if (!distinct || values_[distinct - 1] != a[p]) values_[distinct++] = a[p];
        current[p] = distinct - 1;
      }
      values_.resize(distinct);
    }
    direct_ = static_cast<U>(static_cast<U>(values_.back()) - static_cast<U>(values_.front())) ==
              static_cast<U>(values_.size() - 1);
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
        const int begin = wb * 64;
        const int len = std::min(64, n_ - begin);
        std::uint64_t word = 0;
#if BLUEBERRY_EF_WM_X86
        if (use_avx2 && len == 64) {
          word = pack64_avx2(current.data() + begin, shift);
        } else
#endif
        {
          for (int j = 0; j < len; ++j) word |= std::uint64_t((current[begin + j] >> shift) & 1) << j;
        }
        row[wb] = {word, ones};
        ones += static_cast<std::uint32_t>(std::popcount(word));
      }
      zeros_[h] = n_ - static_cast<int>(ones);
      if (h + 1 == height_) break;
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

  WaveletMatrix(const WaveletMatrix&) = default;
  WaveletMatrix(WaveletMatrix&&) noexcept = default;
  WaveletMatrix& operator=(const WaveletMatrix& other) {
    if (this != &other) {
      WaveletMatrix next(other);
      std::swap(n_, next.n_);
      std::swap(height_, next.height_);
      std::swap(stride_, next.stride_);
      std::swap(mode_, next.mode_);
      std::swap(direct_, next.direct_);
      std::swap(dense_span_, next.dense_span_);
      values_.swap(next.values_);
      blocks_.swap(next.blocks_);
      zeros_.swap(next.zeros_);
      dense_.swap(next.dense_);
      small_.swap(next.small_);
    }
    return *this;
  }
  WaveletMatrix& operator=(WaveletMatrix&&) noexcept = default;

  int size() const { return n_; }
  bool uses_popcnt() const { return mode_ > 0; }
  static bool popcnt_available() { return detect_mode() > 0; }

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
  std::vector<T> kth_smallest_batch(const std::vector<std::array<int, 3>>& queries) const {
    if (queries.empty()) return {};
#if BLUEBERRY_EF_WM_X86
    if (mode_ == 2 && avx2_available()) return batch_avx2(queries);
#endif
    if (mode_ == 2) return batch_impl<2>(queries);
    if (mode_ == 1) return batch_impl<1>(queries);
    return batch_impl<0>(queries);
  }
  int count(int l, int r, T x) const {
    const int code = lower(x);
    if (code == static_cast<int>(values_.size()) || values_[code] != x) return 0;
    if (mode_ == 2) return count_impl<2, false>(l, r, code);
    if (mode_ == 1) return count_impl<1, false>(l, r, code);
    return count_impl<0, false>(l, r, code);
  }
  int range_freq(int l, int r, T upper) const {
    const int code = lower(upper);
    if (mode_ == 2) return count_impl<2, true>(l, r, code);
    if (mode_ == 1) return count_impl<1, true>(l, r, code);
    return count_impl<0, true>(l, r, code);
  }
  int range_freq(int l, int r, T lower_value, T upper) const {
    if (mode_ == 2) return range_freq_impl<2>(l, r, lower_value, upper);
    if (mode_ == 1) return range_freq_impl<1>(l, r, lower_value, upper);
    return range_freq_impl<0>(l, r, lower_value, upper);
  }
  std::optional<T> prev_value(int l, int r, T upper) const {
    const int k = range_freq(l, r, upper);
    return k ? std::optional<T>(kth_smallest(l, r, k - 1)) : std::nullopt;
  }
  std::optional<T> next_value(int l, int r, T lower_value) const {
    const int k = range_freq(l, r, lower_value);
    return k == r - l ? std::nullopt : std::optional<T>(kth_smallest(l, r, k));
  }
};

}  // namespace blueberry::extra_fast

#undef BLUEBERRY_EF_WM_X86
