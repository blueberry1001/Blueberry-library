#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define BLUEBERRY_DFEN2D_X86 1
#else
#define BLUEBERRY_DFEN2D_X86 0
#endif

namespace blueberry {

template <class T, class Coord = long long>
class DynamicFenwickTree2D {
  static_assert(std::is_integral_v<Coord> && std::is_signed_v<Coord>);
  static constexpr bool use_unsigned = std::is_integral_v<T> && !std::is_same_v<T, bool>;
  template <class U, bool> struct AccType { using type = U; };
  template <class U> struct AccType<U, true> { using type = std::make_unsigned_t<U>; };
  using Acc = typename AccType<T, use_unsigned>::type;
  static constexpr std::uint8_t Empty = 128;
  static constexpr int B = 16;
  static constexpr int MaxDepth = 16;

  struct RootEntry {
    std::uint32_t handle = 0;
    Coord y0{};
    Acc v0{};
  };
  struct SmallLeaf {
    std::uint8_t n = 0;
    Coord key[4]{};
    Acc val[4]{};
  };
  struct BLeaf {
    std::uint8_t n = 0;
    Coord key[B]{};
    Acc val[B]{};
  };
  struct BInternal {
    std::uint8_t n = 0;
    Coord sep[B]{};
    std::uint32_t child[B]{};
    Acc child_sum[B]{};
  };

  static bool sse2_available() {
#if BLUEBERRY_DFEN2D_X86 && defined(__SSE2__) && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    return true;
#else
    return false;
#endif
  }
  static bool avx2_available() {
#if BLUEBERRY_DFEN2D_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    return __builtin_cpu_supports("avx2");
#else
    return false;
#endif
  }
  static std::uint64_t hash_key(Coord key) {
    std::uint64_t x = static_cast<std::make_unsigned_t<Coord>>(key);
    if constexpr (sizeof(Coord) > 4) x ^= x >> 32;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    return x ^ (x >> 27);
  }
  unsigned match_group(std::size_t offset, std::uint8_t tag) const {
#if BLUEBERRY_DFEN2D_X86 && defined(__SSE2__)
    if (sse2_) {
      auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i*>(ctrl_.data() + offset));
      auto target = _mm_set1_epi8(static_cast<char>(tag));
#ifdef BLUEBERRY_EXTRA_FAST_USE_ASM
      asm("pcmpeqb {%1,%0|%0,%1}" : "+x"(bytes) : "x"(target));
      return static_cast<unsigned>(_mm_movemask_epi8(bytes));
#else
      return static_cast<unsigned>(_mm_movemask_epi8(_mm_cmpeq_epi8(bytes, target)));
#endif
    }
#endif
    unsigned mask = 0;
    for (unsigned i = 0; i < 16; ++i) mask |= unsigned(ctrl_[offset + i] == tag) << i;
    return mask;
  }
#if BLUEBERRY_DFEN2D_X86
  __attribute__((target("avx2"))) static int lb_i32_avx2(const std::int32_t* sep, int n, std::int32_t key) {
    const __m256i k = _mm256_set1_epi32(key);
    const int m0 = _mm256_movemask_ps(_mm256_castsi256_ps(
        _mm256_cmpgt_epi32(k, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(sep)))));
    if (n <= 8) return std::countr_zero(static_cast<unsigned>((~m0) | (1u << n)));
    const int m1 = _mm256_movemask_ps(_mm256_castsi256_ps(
        _mm256_cmpgt_epi32(k, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(sep + 8)))));
    const unsigned mask = static_cast<unsigned>(m0) | (static_cast<unsigned>(m1) << 8);
    return std::countr_zero((~mask) | (1u << n));
  }
  __attribute__((target("avx2"))) static int lb_i64_avx2(const std::int64_t* sep, int n, std::int64_t key) {
    const __m256i k = _mm256_set1_epi64x(key);
    unsigned mask = static_cast<unsigned>(_mm256_movemask_pd(_mm256_castsi256_pd(
        _mm256_cmpgt_epi64(k, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(sep))))));
    if (n > 4) {
      mask |= static_cast<unsigned>(_mm256_movemask_pd(_mm256_castsi256_pd(
          _mm256_cmpgt_epi64(k, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(sep + 4)))))) << 4;
    }
    if (n > 8) {
      mask |= static_cast<unsigned>(_mm256_movemask_pd(_mm256_castsi256_pd(
          _mm256_cmpgt_epi64(k, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(sep + 8)))))) << 8;
    }
    if (n > 12) {
      mask |= static_cast<unsigned>(_mm256_movemask_pd(_mm256_castsi256_pd(
          _mm256_cmpgt_epi64(k, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(sep + 12)))))) << 12;
    }
    return std::countr_zero((~mask) | (1u << n));
  }
#endif
  int lower_bound_keys(const Coord* sep, int n, Coord key) const {
#if BLUEBERRY_DFEN2D_X86
    if constexpr (sizeof(Coord) == 4) {
      if (avx2_) return lb_i32_avx2(reinterpret_cast<const std::int32_t*>(sep), n, static_cast<std::int32_t>(key));
    } else if constexpr (sizeof(Coord) == 8) {
      if (avx2_) return lb_i64_avx2(reinterpret_cast<const std::int64_t*>(sep), n, static_cast<std::int64_t>(key));
    }
#endif
    int i = 0;
    while (i < n && sep[i] < key) ++i;
    return i;
  }

  static std::uint32_t make_handle(std::uint32_t idx, std::uint32_t tag) { return (idx << 2) | tag; }
  static std::uint32_t handle_idx(std::uint32_t h) { return h >> 2; }
  static std::uint32_t handle_tag(std::uint32_t h) { return h & 3u; }

  const RootEntry* find_root(Coord key) const {
    if (ctrl_.empty()) return nullptr;
    const std::uint64_t h = hash_key(key);
    const std::uint8_t tag = static_cast<std::uint8_t>(h & 127);
    const std::size_t groups = ctrl_.size() / 16;
    std::size_t g = static_cast<std::size_t>(h >> 7) & (groups - 1), step = 0;
    while (true) {
      const std::size_t off = g * 16;
      unsigned cand = match_group(off, tag);
      while (cand) {
        const unsigned at = static_cast<unsigned>(std::countr_zero(cand));
        cand &= cand - 1;
        if (rkeys_[off + at] == key) return &roots_[off + at];
      }
      if (match_group(off, Empty)) return nullptr;
      g = (g + (++step)) & (groups - 1);
    }
  }
  void grow_table(std::size_t cap) {
    std::vector<std::uint8_t> nc(cap, Empty);
    std::vector<Coord> nk(cap);
    std::vector<RootEntry> nr(cap);
    const std::size_t groups = cap / 16;
    for (std::size_t i = 0; i < ctrl_.size(); ++i) {
      if (ctrl_[i] >= 128) continue;
      const std::uint64_t h = hash_key(rkeys_[i]);
      const std::uint8_t tag = static_cast<std::uint8_t>(h & 127);
      std::size_t g = static_cast<std::size_t>(h >> 7) & (groups - 1), step = 0;
      while (true) {
        const std::size_t off = g * 16;
        bool placed = false;
        for (unsigned j = 0; j < 16; ++j) {
          if (nc[off + j] == Empty) {
            nc[off + j] = tag;
            nk[off + j] = rkeys_[i];
            nr[off + j] = roots_[i];
            placed = true;
            break;
          }
        }
        if (placed) break;
        g = (g + (++step)) & (groups - 1);
      }
    }
    ctrl_.swap(nc);
    rkeys_.swap(nk);
    roots_.swap(nr);
  }
  std::pair<RootEntry*, bool> emplace_root(Coord key, Coord y, const Acc& val) {
    if (ctrl_.empty()) grow_table(16);
    else if (used_ >= ctrl_.size() - ctrl_.size() / 8) grow_table(ctrl_.size() * 2);
    const std::uint64_t h = hash_key(key);
    const std::uint8_t tag = static_cast<std::uint8_t>(h & 127);
    const std::size_t groups = ctrl_.size() / 16;
    std::size_t g = static_cast<std::size_t>(h >> 7) & (groups - 1), step = 0;
    while (true) {
      const std::size_t off = g * 16;
      unsigned cand = match_group(off, tag);
      while (cand) {
        const unsigned at = static_cast<unsigned>(std::countr_zero(cand));
        cand &= cand - 1;
        if (rkeys_[off + at] == key) return {&roots_[off + at], false};
      }
      const unsigned holes = match_group(off, Empty);
      if (holes) {
        const unsigned at = static_cast<unsigned>(std::countr_zero(holes));
        ctrl_[off + at] = tag;
        rkeys_[off + at] = key;
        roots_[off + at] = {0u, y, val};
        ++used_;
        return {&roots_[off + at], true};
      }
      g = (g + (++step)) & (groups - 1);
    }
  }

  std::uint32_t alloc_small() {
    if (!free_small_.empty()) {
      const auto id = free_small_.back();
      free_small_.pop_back();
      small_leaves_[id] = SmallLeaf{};
      return id;
    }
    small_leaves_.emplace_back();
    return static_cast<std::uint32_t>(small_leaves_.size() - 1);
  }
  std::uint32_t alloc_leaf() {
    b_leaves_.emplace_back();
    return static_cast<std::uint32_t>(b_leaves_.size() - 1);
  }
  std::uint32_t alloc_internal() {
    b_internals_.emplace_back();
    return static_cast<std::uint32_t>(b_internals_.size() - 1);
  }
  Acc sum_leaf(const BLeaf& lf) const {
    Acc s{};
    for (int i = 0; i < lf.n; ++i) s += lf.val[i];
    return s;
  }
  Acc sum_internal(const BInternal& in) const {
    Acc s{};
    for (int i = 0; i < in.n; ++i) s += in.child_sum[i];
    return s;
  }
  std::uint32_t add_to_handle(std::uint32_t handle, Coord y, const Acc& delta) {
    const std::uint32_t tag = handle_tag(handle);
    if (tag == 1) {
      const std::uint32_t sid = handle_idx(handle);
      auto& sl = small_leaves_[sid];
      int pos = 0;
      while (pos < sl.n && sl.key[pos] < y) ++pos;
      if (pos < sl.n && sl.key[pos] == y) {
        sl.val[pos] += delta;
        return handle;
      }
      if (sl.n < 4) {
        for (int i = sl.n; i > pos; --i) {
          sl.key[i] = sl.key[i - 1];
          sl.val[i] = sl.val[i - 1];
        }
        sl.key[pos] = y;
        sl.val[pos] = delta;
        ++sl.n;
        return handle;
      }
      const std::uint32_t lid = alloc_leaf();
      auto& lf = b_leaves_[lid];
      const auto src = small_leaves_[sid];
      for (int i = 0; i < pos; ++i) { lf.key[i] = src.key[i]; lf.val[i] = src.val[i]; }
      lf.key[pos] = y;
      lf.val[pos] = delta;
      for (int i = pos; i < 4; ++i) { lf.key[i + 1] = src.key[i]; lf.val[i + 1] = src.val[i]; }
      lf.n = 5;
      free_small_.push_back(sid);
      return make_handle(lid, 2);
    }
    std::uint32_t path_node[MaxDepth];
    int path_slot[MaxDepth];
    int depth = 0;
    std::uint32_t cur = handle;
    while (handle_tag(cur) == 3) {
      const std::uint32_t nid = handle_idx(cur);
      const auto& in = b_internals_[nid];
      int i = lower_bound_keys(in.sep, in.n, y);
      if (i == in.n) i = in.n - 1;
      path_node[depth] = nid;
      path_slot[depth] = i;
      ++depth;
      cur = in.child[i];
    }
    const std::uint32_t lid = handle_idx(cur);
    int pos = lower_bound_keys(b_leaves_[lid].key, b_leaves_[lid].n, y);
    if (pos < b_leaves_[lid].n && b_leaves_[lid].key[pos] == y) {
      b_leaves_[lid].val[pos] += delta;
      for (int d = 0; d < depth; ++d) b_internals_[path_node[d]].child_sum[path_slot[d]] += delta;
      return handle;
    }
    std::uint32_t split_right = 0;
    Coord left_max{}, right_max{};
    Acc left_sum{}, right_sum{};
    if (b_leaves_[lid].n < B) {
      auto& lf = b_leaves_[lid];
      for (int i = lf.n; i > pos; --i) { lf.key[i] = lf.key[i - 1]; lf.val[i] = lf.val[i - 1]; }
      lf.key[pos] = y;
      lf.val[pos] = delta;
      ++lf.n;
      for (int d = 0; d < depth; ++d) {
        auto& in = b_internals_[path_node[d]];
        const int s = path_slot[d];
        in.child_sum[s] += delta;
        if (in.sep[s] < y) in.sep[s] = y;
      }
      return handle;
    }
    {
      Coord tk[B + 1];
      Acc tv[B + 1];
      const auto& old = b_leaves_[lid];
      for (int i = 0; i < pos; ++i) { tk[i] = old.key[i]; tv[i] = old.val[i]; }
      tk[pos] = y;
      tv[pos] = delta;
      for (int i = pos; i < B; ++i) { tk[i + 1] = old.key[i]; tv[i + 1] = old.val[i]; }
      const std::uint32_t rid = alloc_leaf();
      auto& lf = b_leaves_[lid];
      auto& rf = b_leaves_[rid];
      constexpr int mid = B / 2;
      lf.n = mid;
      rf.n = B + 1 - mid;
      for (int i = 0; i < mid; ++i) { lf.key[i] = tk[i]; lf.val[i] = tv[i]; }
      for (int i = mid; i < B; ++i) lf.key[i] = Coord{};
      for (int i = 0; i < rf.n; ++i) { rf.key[i] = tk[mid + i]; rf.val[i] = tv[mid + i]; }
      left_max = lf.key[lf.n - 1];
      right_max = rf.key[rf.n - 1];
      left_sum = sum_leaf(lf);
      right_sum = sum_leaf(rf);
      split_right = make_handle(rid, 2);
    }
    std::uint32_t left_handle = cur;
    for (int d = depth - 1; d >= 0; --d) {
      const std::uint32_t nid = path_node[d];
      const int s = path_slot[d];
      if (!split_right) {
        auto& in = b_internals_[nid];
        in.child_sum[s] += delta;
        if (in.sep[s] < y) in.sep[s] = y;
        continue;
      }
      if (b_internals_[nid].n < B) {
        auto& in = b_internals_[nid];
        for (int i = in.n; i > s + 1; --i) {
          in.sep[i] = in.sep[i - 1];
          in.child[i] = in.child[i - 1];
          in.child_sum[i] = in.child_sum[i - 1];
        }
        in.sep[s] = left_max;
        in.child[s] = left_handle;
        in.child_sum[s] = left_sum;
        in.sep[s + 1] = right_max;
        in.child[s + 1] = split_right;
        in.child_sum[s + 1] = right_sum;
        ++in.n;
        split_right = 0;
        continue;
      }
      Coord ts[B + 1];
      std::uint32_t tc[B + 1];
      Acc tsum[B + 1];
      const auto& old = b_internals_[nid];
      for (int i = 0; i < s; ++i) { ts[i] = old.sep[i]; tc[i] = old.child[i]; tsum[i] = old.child_sum[i]; }
      ts[s] = left_max; tc[s] = left_handle; tsum[s] = left_sum;
      ts[s + 1] = right_max; tc[s + 1] = split_right; tsum[s + 1] = right_sum;
      for (int i = s + 1; i < B; ++i) {
        ts[i + 1] = old.sep[i];
        tc[i + 1] = old.child[i];
        tsum[i + 1] = old.child_sum[i];
      }
      const std::uint32_t rnid = alloc_internal();
      auto& lin = b_internals_[nid];
      auto& rin = b_internals_[rnid];
      constexpr int mid = B / 2;
      lin.n = mid;
      rin.n = B + 1 - mid;
      for (int i = 0; i < mid; ++i) { lin.sep[i] = ts[i]; lin.child[i] = tc[i]; lin.child_sum[i] = tsum[i]; }
      for (int i = mid; i < B; ++i) lin.sep[i] = Coord{};
      for (int i = 0; i < rin.n; ++i) { rin.sep[i] = ts[mid + i]; rin.child[i] = tc[mid + i]; rin.child_sum[i] = tsum[mid + i]; }
      left_max = lin.sep[lin.n - 1];
      right_max = rin.sep[rin.n - 1];
      left_sum = sum_internal(lin);
      right_sum = sum_internal(rin);
      left_handle = make_handle(nid, 3);
      split_right = make_handle(rnid, 3);
    }
    if (split_right) {
      const std::uint32_t nroot = alloc_internal();
      auto& rt = b_internals_[nroot];
      rt.n = 2;
      rt.sep[0] = left_max;
      rt.child[0] = left_handle;
      rt.child_sum[0] = left_sum;
      rt.sep[1] = right_max;
      rt.child[1] = split_right;
      rt.child_sum[1] = right_sum;
      return make_handle(nroot, 3);
    }
    return handle;
  }

  Acc prefix_handle(std::uint32_t h, Coord high) const {
    Acc ans{};
    while (handle_tag(h) == 3) {
      const auto& in = b_internals_[handle_idx(h)];
      const int i = lower_bound_keys(in.sep, in.n, high);
      for (int k = 0; k < i; ++k) ans += in.child_sum[k];
      if (i == in.n) return ans;
      h = in.child[i];
    }
    const std::uint32_t tag = handle_tag(h);
    if (tag == 1) {
      const auto& sl = small_leaves_[handle_idx(h)];
      for (int i = 0; i < sl.n && sl.key[i] < high; ++i) ans += sl.val[i];
    } else {
      const auto& lf = b_leaves_[handle_idx(h)];
      for (int i = 0; i < lf.n && lf.key[i] < high; ++i) ans += lf.val[i];
    }
    return ans;
  }
  Acc suffix_handle(std::uint32_t h, Coord low) const {
    Acc ans{};
    while (handle_tag(h) == 3) {
      const auto& in = b_internals_[handle_idx(h)];
      const int i = lower_bound_keys(in.sep, in.n, low);
      if (i == in.n) return ans;
      for (int k = i + 1; k < in.n; ++k) ans += in.child_sum[k];
      h = in.child[i];
    }
    const auto& lf = b_leaves_[handle_idx(h)];
    for (int i = lower_bound_keys(lf.key, lf.n, low); i < lf.n; ++i) ans += lf.val[i];
    return ans;
  }
  Acc range_root(const RootEntry& re, Coord low, Coord high) const {
    if (re.handle == 0) return low <= re.y0 && re.y0 < high ? re.v0 : Acc{};
    std::uint32_t h = re.handle;
    if (low == 0 && high == m_) {
      const std::uint32_t tag = handle_tag(h);
      if (tag == 1) {
        const auto& sl = small_leaves_[handle_idx(h)];
        Acc s{};
        for (int i = 0; i < sl.n; ++i) s += sl.val[i];
        return s;
      }
      if (tag == 2) return sum_leaf(b_leaves_[handle_idx(h)]);
      return sum_internal(b_internals_[handle_idx(h)]);
    }
    while (handle_tag(h) == 3) {
      const auto& in = b_internals_[handle_idx(h)];
      const int il = lower_bound_keys(in.sep, in.n, low);
      if (il == in.n) return Acc{};
      const int ih = lower_bound_keys(in.sep, in.n, high);
      if (il == ih) {
        h = in.child[il];
        continue;
      }
      Acc ans{};
      for (int k = il + 1; k < ih; ++k) ans += in.child_sum[k];
      ans += suffix_handle(in.child[il], low);
      if (ih < in.n) ans += prefix_handle(in.child[ih], high);
      return ans;
    }
    const std::uint32_t tag = handle_tag(h);
    Acc ans{};
    if (tag == 1) {
      const auto& sl = small_leaves_[handle_idx(h)];
      for (int i = 0; i < sl.n && sl.key[i] < high; ++i) if (sl.key[i] >= low) ans += sl.val[i];
    } else {
      const auto& lf = b_leaves_[handle_idx(h)];
      for (int i = lower_bound_keys(lf.key, lf.n, low); i < lf.n && lf.key[i] < high; ++i) ans += lf.val[i];
    }
    return ans;
  }
  Acc pref_root(const RootEntry& re, Coord high) const {
    if (re.handle == 0) return re.y0 < high ? re.v0 : Acc{};
    return prefix_handle(re.handle, high);
  }

  Coord n_ = 0, m_ = 0;
  std::size_t used_ = 0;
  bool sse2_ = sse2_available();
  bool avx2_ = avx2_available();
  std::vector<std::uint8_t> ctrl_;
  std::vector<Coord> rkeys_;
  std::vector<RootEntry> roots_;
  std::vector<SmallLeaf> small_leaves_;
  std::vector<std::uint32_t> free_small_;
  std::vector<BLeaf> b_leaves_;
  std::vector<BInternal> b_internals_;

 public:
  DynamicFenwickTree2D() = default;
  DynamicFenwickTree2D(Coord n, Coord m) : n_(n), m_(m) {}
  DynamicFenwickTree2D(const DynamicFenwickTree2D&) = default;
  DynamicFenwickTree2D& operator=(const DynamicFenwickTree2D&) = default;
  DynamicFenwickTree2D(DynamicFenwickTree2D&& other) noexcept(
      std::is_nothrow_move_constructible_v<std::vector<RootEntry>> &&
      std::is_nothrow_move_constructible_v<std::vector<SmallLeaf>> &&
      std::is_nothrow_move_constructible_v<std::vector<BLeaf>> &&
      std::is_nothrow_move_constructible_v<std::vector<BInternal>>)
      : n_(std::exchange(other.n_, 0)),
        m_(std::exchange(other.m_, 0)),
        used_(std::exchange(other.used_, 0)),
        sse2_(other.sse2_),
        avx2_(other.avx2_),
        ctrl_(std::move(other.ctrl_)),
        rkeys_(std::move(other.rkeys_)),
        roots_(std::move(other.roots_)),
        small_leaves_(std::move(other.small_leaves_)),
        free_small_(std::move(other.free_small_)),
        b_leaves_(std::move(other.b_leaves_)),
        b_internals_(std::move(other.b_internals_)) {
    other.ctrl_.clear();
    other.rkeys_.clear();
    other.roots_.clear();
    other.small_leaves_.clear();
    other.free_small_.clear();
    other.b_leaves_.clear();
    other.b_internals_.clear();
  }
  DynamicFenwickTree2D& operator=(DynamicFenwickTree2D&& other) noexcept(
      std::is_nothrow_move_assignable_v<std::vector<RootEntry>> &&
      std::is_nothrow_move_assignable_v<std::vector<SmallLeaf>> &&
      std::is_nothrow_move_assignable_v<std::vector<BLeaf>> &&
      std::is_nothrow_move_assignable_v<std::vector<BInternal>>) {
    if (this == &other) return *this;
    n_ = std::exchange(other.n_, 0);
    m_ = std::exchange(other.m_, 0);
    used_ = std::exchange(other.used_, 0);
    sse2_ = other.sse2_;
    avx2_ = other.avx2_;
    ctrl_ = std::move(other.ctrl_);
    rkeys_ = std::move(other.rkeys_);
    roots_ = std::move(other.roots_);
    small_leaves_ = std::move(other.small_leaves_);
    free_small_ = std::move(other.free_small_);
    b_leaves_ = std::move(other.b_leaves_);
    b_internals_ = std::move(other.b_internals_);
    other.ctrl_.clear();
    other.rkeys_.clear();
    other.roots_.clear();
    other.small_leaves_.clear();
    other.free_small_.clear();
    other.b_leaves_.clear();
    other.b_internals_.clear();
    return *this;
  }

  Coord height() const { return n_; }
  Coord width() const { return m_; }

  void add(Coord x, Coord y, const T& value) {
    const Acc delta = static_cast<Acc>(value);
    for (Coord i = x + 1;;) {
      auto [entry, inserted] = emplace_root(i, y, delta);
      if (!inserted) {
        if (entry->handle == 0) {
          if (entry->y0 == y) {
            entry->v0 += delta;
          } else {
            const std::uint32_t sid = alloc_small();
            auto& sl = small_leaves_[sid];
            sl.n = 2;
            if (entry->y0 < y) {
              sl.key[0] = entry->y0; sl.val[0] = entry->v0;
              sl.key[1] = y; sl.val[1] = delta;
            } else {
              sl.key[0] = y; sl.val[0] = delta;
              sl.key[1] = entry->y0; sl.val[1] = entry->v0;
            }
            entry->handle = make_handle(sid, 1);
          }
        } else {
          entry->handle = add_to_handle(entry->handle, y, delta);
        }
      }
      const Coord step = i & -i;
      if (step > n_ - i) break;
      i += step;
    }
  }

  T pref(Coord x, Coord y) const {
    if constexpr (use_unsigned) {
      Acc answer = 0;
      for (; x > 0; x -= x & -x) {
        const auto* re = find_root(x);
        if (re) answer += pref_root(*re, y);
      }
      return static_cast<T>(answer);
    } else {
      T answer{};
      for (; x > 0; x -= x & -x) {
        const auto* re = find_root(x);
        if (re) answer += pref_root(*re, y);
      }
      return answer;
    }
  }

  T sum(Coord left, Coord down, Coord right, Coord up) const {
    if (left == right || down == up) return T{};
    if constexpr (use_unsigned) {
      Acc a = 0, b = 0;
      while (left != right) {
        if (left < right) {
          const auto* re = find_root(right);
          if (re) a += range_root(*re, down, up);
          right -= right & -right;
        } else {
          const auto* re = find_root(left);
          if (re) b += range_root(*re, down, up);
          left -= left & -left;
        }
      }
      return static_cast<T>(a - b);
    } else {
      return pref(right, up) - pref(left, up) - pref(right, down) + pref(left, down);
    }
  }

  T get(Coord x, Coord y) const { return sum(x, y, x + 1, y + 1); }
};

}  // namespace blueberry

#undef BLUEBERRY_DFEN2D_X86
