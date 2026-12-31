#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define BLUEBERRY_BTRIE_X86 1
#else
#define BLUEBERRY_BTRIE_X86 0
#endif

namespace blueberry {

template <class UInt = std::uint32_t, int Bits = std::numeric_limits<UInt>::digits>
class BinaryTrie {
  static_assert(std::is_integral_v<UInt> && std::is_unsigned_v<UInt> && !std::is_same_v<UInt, bool>);
  static_assert(1 <= Bits && Bits <= std::numeric_limits<UInt>::digits);
  static constexpr int Dig = std::numeric_limits<UInt>::digits;
  static constexpr int MaxDepth = (Bits + 3) / 4;

  struct Node {
    UInt prefix = 0;
    std::uint16_t exist = 0, leaf = 0;
    std::uint8_t shift = 0;
    int total = 0;
    int child_cnt[16]{};
    UInt child_val[16]{};
  };

  std::vector<Node> nodes_;
  std::vector<int> free_;
  int root_ = -1;
  int size_ = 0;
  int single_cnt_ = 0;
  UInt single_val_ = 0;

  static UInt shr_above(UInt x, int shift) {
    return shift + 4 >= Dig ? UInt{0} : static_cast<UInt>(x >> (shift + 4));
  }
  static UInt prefix_mask(int shift) {
    return shift + 4 >= Dig ? UInt{0} : static_cast<UInt>(static_cast<UInt>(~UInt{0}) << (shift + 4));
  }
  static int split_shift(UInt a, UInt b) {
    return (std::bit_width(static_cast<UInt>(a ^ b)) - 1) & ~3;
  }
  static std::uint16_t perm16(std::uint16_t m, int xb) {
    if (xb & 1) m = static_cast<std::uint16_t>(((m & 0x5555u) << 1) | ((m & 0xAAAAu) >> 1));
    if (xb & 2) m = static_cast<std::uint16_t>(((m & 0x3333u) << 2) | ((m & 0xCCCCu) >> 2));
    if (xb & 4) m = static_cast<std::uint16_t>(((m & 0x0F0Fu) << 4) | ((m & 0xF0F0u) >> 4));
    if (xb & 8) m = static_cast<std::uint16_t>((m << 8) | (m >> 8));
    return m;
  }
  static bool avx2_available() {
#if BLUEBERRY_BTRIE_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    return __builtin_cpu_supports("avx2");
#else
    return false;
#endif
  }
#if BLUEBERRY_BTRIE_X86
  __attribute__((target("avx2"))) static int sum_before_avx2(const int* cnt, int slot) {
    alignas(32) static constexpr int idx0[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    alignas(32) static constexpr int idx1[8] = {8, 9, 10, 11, 12, 13, 14, 15};
    const __m256i s = _mm256_set1_epi32(slot);
    const __m256i v0 = _mm256_and_si256(
        _mm256_loadu_si256(reinterpret_cast<const __m256i*>(cnt)),
        _mm256_cmpgt_epi32(s, _mm256_load_si256(reinterpret_cast<const __m256i*>(idx0))));
    const __m256i v1 = _mm256_and_si256(
        _mm256_loadu_si256(reinterpret_cast<const __m256i*>(cnt + 8)),
        _mm256_cmpgt_epi32(s, _mm256_load_si256(reinterpret_cast<const __m256i*>(idx1))));
    const __m256i sum8 = _mm256_add_epi32(v0, v1);
    const __m128i lo = _mm256_castsi256_si128(sum8);
    const __m128i hi = _mm256_extracti128_si256(sum8, 1);
    __m128i s4 = _mm_add_epi32(lo, hi);
    s4 = _mm_add_epi32(s4, _mm_shuffle_epi32(s4, 0x4E));
    s4 = _mm_add_epi32(s4, _mm_shuffle_epi32(s4, 0xB1));
    return _mm_cvtsi128_si32(s4);
  }
  __attribute__((target("avx2"))) static int scan8_avx2(const int* p, int& rem) {
    __m256i x = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
    x = _mm256_add_epi32(x, _mm256_slli_si256(x, 4));
    x = _mm256_add_epi32(x, _mm256_slli_si256(x, 8));
    const int low_total = _mm256_extract_epi32(x, 3);
    x = _mm256_add_epi32(x, _mm256_permute2x128_si256(_mm256_setzero_si256(), _mm256_set1_epi32(low_total), 0x20));
    const int mask = _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(x, _mm256_set1_epi32(rem))));
    if (mask) {
      const int idx = std::countr_zero(static_cast<unsigned>(mask));
      if (idx > 0) {
        alignas(32) int buf[8];
        _mm256_store_si256(reinterpret_cast<__m256i*>(buf), x);
        rem -= buf[idx - 1];
      }
      return idx;
    }
    rem -= _mm256_extract_epi32(x, 7);
    return -1;
  }
  __attribute__((target("avx2"))) static std::pair<int, int> kth_slot_avx2(const int* cnt, int k) {
    const int i0 = scan8_avx2(cnt, k);
    if (i0 >= 0) return {i0, k};
    const int i1 = scan8_avx2(cnt + 8, k);
    return {8 + i1, k};
  }
#endif
  static int sum_before(const int* cnt, int slot) {
#if BLUEBERRY_BTRIE_X86
    if (slot >= 6 && avx2_available()) return sum_before_avx2(cnt, slot);
#endif
    int res = 0;
    for (int i = 0; i < slot; ++i) res += cnt[i];
    return res;
  }
  static std::pair<int, int> kth_slot(const int* cnt, int k) {
#if BLUEBERRY_BTRIE_X86
    if (avx2_available()) return kth_slot_avx2(cnt, k);
#endif
    for (int i = 0; i < 16; ++i) {
      if (k < cnt[i]) return {i, k};
      k -= cnt[i];
    }
    return {15, k};
  }
  int allocate() {
    if (!free_.empty()) {
      const int v = free_.back();
      free_.pop_back();
      nodes_[v] = Node{};
      return v;
    }
    nodes_.push_back(Node{});
    return static_cast<int>(nodes_.size()) - 1;
  }
  int make_split(int shift, UInt a, int cnt_a, bool leaf_a, UInt b, int cnt_b) {
    const int nv = allocate();
    auto& n = nodes_[nv];
    n.shift = static_cast<std::uint8_t>(shift);
    n.prefix = a & prefix_mask(shift);
    n.total = cnt_a + cnt_b;
    const int sa = static_cast<int>((a >> shift) & UInt{15});
    const int sb = static_cast<int>((b >> shift) & UInt{15});
    n.exist = static_cast<std::uint16_t>((1u << sa) | (1u << sb));
    n.leaf = static_cast<std::uint16_t>((leaf_a ? (1u << sa) : 0u) | (1u << sb));
    n.child_cnt[sa] = cnt_a;
    n.child_val[sa] = a;
    n.child_cnt[sb] = cnt_b;
    n.child_val[sb] = b;
    return nv;
  }
  int make_split_node(int shift, int old_v, UInt old_prefix, int old_total, UInt x) {
    const int nv = allocate();
    auto& n = nodes_[nv];
    n.shift = static_cast<std::uint8_t>(shift);
    n.prefix = x & prefix_mask(shift);
    n.total = old_total + 1;
    const int so = static_cast<int>((old_prefix >> shift) & UInt{15});
    const int sx = static_cast<int>((x >> shift) & UInt{15});
    n.exist = static_cast<std::uint16_t>((1u << so) | (1u << sx));
    n.leaf = static_cast<std::uint16_t>(1u << sx);
    n.child_cnt[so] = old_total;
    n.child_val[so] = static_cast<UInt>(old_v);
    n.child_cnt[sx] = 1;
    n.child_val[sx] = x;
    return nv;
  }

 public:
  BinaryTrie() = default;
  BinaryTrie(const BinaryTrie&) = default;
  BinaryTrie& operator=(const BinaryTrie&) = default;
  BinaryTrie(BinaryTrie&& other) noexcept
      : nodes_(std::move(other.nodes_)),
        free_(std::move(other.free_)),
        root_(std::exchange(other.root_, -1)),
        size_(std::exchange(other.size_, 0)),
        single_cnt_(std::exchange(other.single_cnt_, 0)),
        single_val_(std::exchange(other.single_val_, 0)) {
    other.nodes_.clear();
    other.free_.clear();
  }
  BinaryTrie& operator=(BinaryTrie&& other) noexcept {
    if (this != &other) {
      nodes_ = std::move(other.nodes_);
      free_ = std::move(other.free_);
      root_ = std::exchange(other.root_, -1);
      size_ = std::exchange(other.size_, 0);
      single_cnt_ = std::exchange(other.single_cnt_, 0);
      single_val_ = std::exchange(other.single_val_, 0);
      other.nodes_.clear();
      other.free_.clear();
    }
    return *this;
  }

  int size() const { return size_; }
  bool empty() const { return size_ == 0; }

  void insert(UInt value) {
    if (size_ == 0) {
      single_val_ = value;
      single_cnt_ = 1;
      size_ = 1;
      return;
    }
    if (root_ == -1) {
      if (value == single_val_) {
        ++single_cnt_;
        ++size_;
        return;
      }
      root_ = make_split(split_shift(single_val_, value), single_val_, single_cnt_, true, value, 1);
      ++size_;
      return;
    }
    ++size_;
    int parent = -1, pslot = 0, v = root_;
    while (true) {
      const UInt diff = shr_above(static_cast<UInt>(nodes_[v].prefix ^ value), nodes_[v].shift);
      if (diff != 0) {
        const int ns = (std::bit_width(diff) - 1 + nodes_[v].shift + 4) & ~3;
        const UInt old_prefix = nodes_[v].prefix;
        const int old_total = nodes_[v].total;
        const int nv = make_split_node(ns, v, old_prefix, old_total, value);
        if (parent == -1) root_ = nv;
        else nodes_[parent].child_val[pslot] = static_cast<UInt>(nv);
        return;
      }
      ++nodes_[v].total;
      const int s = static_cast<int>((value >> nodes_[v].shift) & UInt{15});
      const std::uint16_t sm = static_cast<std::uint16_t>(1u << s);
      ++nodes_[v].child_cnt[s];
      if (!(nodes_[v].exist & sm)) {
        nodes_[v].exist |= sm;
        nodes_[v].leaf |= sm;
        nodes_[v].child_val[s] = value;
        return;
      }
      if (nodes_[v].leaf & sm) {
        const UInt old_val = nodes_[v].child_val[s];
        if (old_val == value) return;
        const int old_cnt = nodes_[v].child_cnt[s] - 1;
        const int nv = make_split(split_shift(old_val, value), old_val, old_cnt, true, value, 1);
        nodes_[v].leaf = static_cast<std::uint16_t>(nodes_[v].leaf & ~sm);
        nodes_[v].child_val[s] = static_cast<UInt>(nv);
        return;
      }
      parent = v;
      pslot = s;
      v = static_cast<int>(nodes_[v].child_val[s]);
    }
  }

  int count(UInt value) const {
    if (size_ == 0) return 0;
    if (root_ == -1) return value == single_val_ ? single_cnt_ : 0;
    int v = root_;
    while (true) {
      const auto& n = nodes_[v];
      if (shr_above(static_cast<UInt>(n.prefix ^ value), n.shift) != 0) return 0;
      const int s = static_cast<int>((value >> n.shift) & UInt{15});
      const std::uint16_t sm = static_cast<std::uint16_t>(1u << s);
      if (!(n.exist & sm)) return 0;
      if (n.leaf & sm) return n.child_val[s] == value ? n.child_cnt[s] : 0;
      v = static_cast<int>(n.child_val[s]);
    }
  }

  bool erase(UInt value) {
    if (size_ == 0) return false;
    if (root_ == -1) {
      if (value != single_val_) return false;
      --single_cnt_;
      --size_;
      return true;
    }
    int pnode[MaxDepth];
    int pslot[MaxDepth];
    int depth = 0, v = root_;
    while (true) {
      const auto& n = nodes_[v];
      if (shr_above(static_cast<UInt>(n.prefix ^ value), n.shift) != 0) return false;
      const int s = static_cast<int>((value >> n.shift) & UInt{15});
      const std::uint16_t sm = static_cast<std::uint16_t>(1u << s);
      if (!(n.exist & sm)) return false;
      if (n.leaf & sm) {
        if (n.child_val[s] != value) return false;
        --size_;
        for (int i = 0; i < depth; ++i) {
          --nodes_[pnode[i]].total;
          --nodes_[pnode[i]].child_cnt[pslot[i]];
        }
        auto& cur = nodes_[v];
        --cur.total;
        if (--cur.child_cnt[s] > 0) return true;
        cur.exist = static_cast<std::uint16_t>(cur.exist & ~sm);
        cur.leaf = static_cast<std::uint16_t>(cur.leaf & ~sm);
        if (std::popcount(cur.exist) == 1) {
          const int only = std::countr_zero(cur.exist);
          const bool only_leaf = (cur.leaf & (1u << only)) != 0;
          const UInt only_val = cur.child_val[only];
          const int only_cnt = cur.child_cnt[only];
          free_.push_back(v);
          if (depth == 0) {
            if (only_leaf) {
              root_ = -1;
              single_val_ = only_val;
              single_cnt_ = only_cnt;
            } else {
              root_ = static_cast<int>(only_val);
            }
          } else {
            const int par = pnode[depth - 1], ps = pslot[depth - 1];
            nodes_[par].child_val[ps] = only_val;
            if (only_leaf) nodes_[par].leaf |= static_cast<std::uint16_t>(1u << ps);
          }
        }
        return true;
      }
      pnode[depth] = v;
      pslot[depth] = s;
      ++depth;
      v = static_cast<int>(n.child_val[s]);
    }
  }

  int rank(UInt value) const {
    if (size_ == 0) return 0;
    if (root_ == -1) return single_val_ < value ? single_cnt_ : 0;
    int ans = 0, v = root_;
    while (true) {
      const auto& n = nodes_[v];
      if (shr_above(static_cast<UInt>(n.prefix ^ value), n.shift) != 0)
        return n.prefix < value ? ans + n.total : ans;
      const int s = static_cast<int>((value >> n.shift) & UInt{15});
      ans += sum_before(n.child_cnt, s);
      const std::uint16_t sm = static_cast<std::uint16_t>(1u << s);
      if (!(n.exist & sm)) return ans;
      if (n.leaf & sm) return ans + (n.child_val[s] < value ? n.child_cnt[s] : 0);
      v = static_cast<int>(n.child_val[s]);
    }
  }

  std::optional<UInt> kth(int k) const {
    if (k < 0 || k >= size_) return std::nullopt;
    if (root_ == -1) return single_val_;
    int v = root_;
    while (true) {
      const auto& n = nodes_[v];
      const auto [s, rem] = kth_slot(n.child_cnt, k);
      k = rem;
      if (n.leaf & (1u << s)) return n.child_val[s];
      v = static_cast<int>(n.child_val[s]);
    }
  }

  std::optional<UInt> xor_min(UInt value) const {
    if (size_ == 0) return std::nullopt;
    if (root_ == -1) return static_cast<UInt>(single_val_ ^ value);
    int v = root_;
    while (true) {
      const auto& n = nodes_[v];
      const int xb = static_cast<int>((value >> n.shift) & UInt{15});
      const int s = std::countr_zero(perm16(n.exist, xb)) ^ xb;
      if (n.leaf & (1u << s)) return static_cast<UInt>(n.child_val[s] ^ value);
      v = static_cast<int>(n.child_val[s]);
    }
  }

  void clear() {
    root_ = -1;
    size_ = 0;
    single_cnt_ = 0;
    single_val_ = 0;
    std::vector<Node>().swap(nodes_);
    std::vector<int>().swap(free_);
  }
};

}  // namespace blueberry

#undef BLUEBERRY_BTRIE_X86
