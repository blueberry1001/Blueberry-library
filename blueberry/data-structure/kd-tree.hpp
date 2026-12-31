#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define BLUEBERRY_KD_X86 1
#else
#define BLUEBERRY_KD_X86 0
#endif

namespace blueberry {

template <class Coord, class S, auto op, auto e>
class KDTree {
  struct Node {
    Coord xmin, xmax, ymin, ymax;
    int right, parent;
    S product;
  };
  std::vector<Node> nodes_;
  std::vector<int> where_;
  bool sse2_ = sse2_available();
  bool avx2_ = avx2_available();

  static bool sse2_available() {
#if BLUEBERRY_KD_X86 && defined(__SSE2__) && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    return true;
#else
    return false;
#endif
  }
  static bool avx2_available() {
#if BLUEBERRY_KD_X86 && !defined(BLUEBERRY_EXTRA_FAST_FORCE_SCALAR)
    return __builtin_cpu_supports("avx2");
#else
    return false;
#endif
  }
#if BLUEBERRY_KD_X86
  __attribute__((target("sse2"))) S prod_i32(int xl, int yl, int xr, int yr) const {
    const __m128i qlo = _mm_set_epi32(yl, yl, xl, xl);
    const __m128i qhi = _mm_set_epi32(yr, yr, xr, xr);
    int stk[64], top = 0;
    stk[top++] = 0;
    S ans = e();
    while (top) {
      const int id = stk[--top];
      const auto& n = nodes_[id];
      const __m128i box = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&n.xmin));
      const int mlo = _mm_movemask_ps(_mm_castsi128_ps(_mm_cmpgt_epi32(qlo, box)));
      const int mhi = _mm_movemask_ps(_mm_castsi128_ps(_mm_cmpgt_epi32(qhi, box)));
      if ((mlo & 0xA) || (mhi & 0x5) != 0x5) continue;
      if (!(mlo & 0x5) && (mhi & 0xA) == 0xA) { ans = op(ans, n.product); continue; }
      stk[top++] = n.right;
      stk[top++] = id + 1;
    }
    return ans;
  }
  __attribute__((target("avx2"))) S prod_i64(long long xl, long long yl, long long xr, long long yr) const {
    const __m256i qlo = _mm256_set_epi64x(yl, yl, xl, xl);
    const __m256i qhi = _mm256_set_epi64x(yr, yr, xr, xr);
    int stk[64], top = 0;
    stk[top++] = 0;
    S ans = e();
    while (top) {
      const int id = stk[--top];
      const auto& n = nodes_[id];
      const __m256i box = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(&n.xmin));
      const int mlo = _mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpgt_epi64(qlo, box)));
      const int mhi = _mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpgt_epi64(qhi, box)));
      if ((mlo & 0xA) || (mhi & 0x5) != 0x5) continue;
      if (!(mlo & 0x5) && (mhi & 0xA) == 0xA) { ans = op(ans, n.product); continue; }
      stk[top++] = n.right;
      stk[top++] = id + 1;
    }
    return ans;
  }
#endif

 public:
  KDTree(const std::vector<std::pair<Coord, Coord>>& points, const std::vector<S>& values)
      : where_(points.size()) {
    if (points.empty()) return;
    nodes_.reserve(2 * points.size() - 1);
    std::vector<int> ids(points.size());
    std::iota(ids.begin(), ids.end(), 0);
    auto build = [&](auto&& self, int l, int r, int parent, int axis) -> int {
      const int id = static_cast<int>(nodes_.size()), p = ids[l];
      nodes_.push_back({points[p].first, points[p].first, points[p].second, points[p].second, -1, parent, values[p]});
      if (r - l == 1) { where_[p] = id; return id; }
      const int middle = l + (r - l) / 2;
      std::nth_element(ids.begin() + l, ids.begin() + middle, ids.begin() + r, [&](int a, int b) {
        const Coord& x = axis ? points[a].second : points[a].first;
        const Coord& y = axis ? points[b].second : points[b].first;
        if (x < y) return true;
        if (y < x) return false;
        return a < b;
      });
      const int a = self(self, l, middle, id, axis ^ 1);
      const int b = self(self, middle, r, id, axis ^ 1);
      auto& n = nodes_[id];
      n.right = b;
      n.xmin = std::min(nodes_[a].xmin, nodes_[b].xmin);
      n.xmax = std::max(nodes_[a].xmax, nodes_[b].xmax);
      n.ymin = std::min(nodes_[a].ymin, nodes_[b].ymin);
      n.ymax = std::max(nodes_[a].ymax, nodes_[b].ymax);
      n.product = op(nodes_[a].product, nodes_[b].product);
      return id;
    };
    build(build, 0, size(), -1, 0);
  }

  int size() const { return static_cast<int>(where_.size()); }
  S get(int p) const { return nodes_[where_[p]].product; }
  void set(int p, const S& value) {
    int id = where_[p];
    nodes_[id].product = value;
    while ((id = nodes_[id].parent) != -1)
      nodes_[id].product = op(nodes_[id + 1].product, nodes_[nodes_[id].right].product);
  }
  S prod(Coord xl, Coord yl, Coord xr, Coord yr) const {
    if (nodes_.empty() || !(xl < xr) || !(yl < yr)) return e();
#if BLUEBERRY_KD_X86
    if constexpr (std::is_integral_v<Coord> && std::is_signed_v<Coord> && sizeof(Coord) == 4) {
      if (sse2_) return prod_i32(static_cast<int>(xl), static_cast<int>(yl), static_cast<int>(xr), static_cast<int>(yr));
    } else if constexpr (std::is_integral_v<Coord> && std::is_signed_v<Coord> && sizeof(Coord) == 8) {
      if (avx2_) return prod_i64(static_cast<long long>(xl), static_cast<long long>(yl), static_cast<long long>(xr), static_cast<long long>(yr));
    }
#endif
    int stk[64], top = 0;
    stk[top++] = 0;
    S ans = e();
    while (top) {
      const int id = stk[--top];
      const auto& n = nodes_[id];
      if (n.xmax < xl || !(n.xmin < xr) || n.ymax < yl || !(n.ymin < yr)) continue;
      if (!(n.xmin < xl) && n.xmax < xr && !(n.ymin < yl) && n.ymax < yr) { ans = op(ans, n.product); continue; }
      stk[top++] = n.right;
      stk[top++] = id + 1;
    }
    return ans;
  }
  S all_prod() const { return nodes_.empty() ? e() : nodes_[0].product; }
};

}  // namespace blueberry

#undef BLUEBERRY_KD_X86
