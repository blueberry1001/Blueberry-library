#pragma once

#include <algorithm>
#include <bit>
#include <cassert>
#include <climits>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>
#include "formal-power-series.hpp"

namespace blueberry {
namespace polynomial_detail {
template <class Mint>
void check_size(std::size_t n, std::size_t m) {
  static_assert(atcoder::internal::is_static_modint<Mint>::value);
  assert(n < static_cast<std::size_t>(Mint::mod()));
  assert(m < static_cast<std::size_t>(Mint::mod()));
  assert(n + m + 1 <= static_cast<std::size_t>(INT_MAX / 8));
  [[maybe_unused]] auto length = std::bit_ceil(n + m + 1);
  assert((Mint::mod() - 1) % (4 * length) == 0);
}

template <class Mint>
struct ProductTree {
  using Poly = FormalPowerSeries<Mint>;
  static constexpr int block = 16;
  const std::vector<Mint>& x;
  std::vector<Poly> product, spectrum;
  explicit ProductTree(const std::vector<Mint>& points)
      : x(points), product(2 * std::bit_ceil((x.size() + block - 1) / block)), spectrum(product.size()) {
    build(1, 0, x.size());
  }
  void build(int v, int l, int r) {
    const int n = r - l;
    auto& q = product[v];
    if (n <= block) {
      q.resize(n + 1);
      q[0] = 1;
      for (int i = l; i < r; ++i) {
        for (int j = i - l + 1; j > 0; --j) q[j] = q[j - 1] - x[i] * q[j];
        q[0] *= -x[i];
      }
      return;
    }
    const int mid = (l + r) / 2, z = std::bit_ceil(unsigned(n));
    build(2 * v, l, mid);
    build(2 * v + 1, mid, r);
    for (int c : {2 * v, 2 * v + 1}) {
      if (product[c].size() <= block + 1) spectrum[c] = product[c];
      else spectrum[c] = std::move(product[c]);
      spectrum[c].resize(z);
      fps_detail::ntt(spectrum[c]);
    }
    q = spectrum[2 * v].dot(spectrum[2 * v + 1]);
    fps_detail::intt(q);
    q.resize(n + 1);
    if (z == n) q[0] -= 1, q[n] = 1;
  }
  template <class F>
  void leaf(int v, int l, int r, F visit) const {
    for (int i = l; i < r; ++i) {
      Mint c = 0;
      for (int j = 0; j < r - l; ++j) {
        c = c * x[i] + product[v][r - l - j];
        visit(i, j, c);
      }
    }
  }
  std::vector<Mint> evaluate(std::span<const Mint> f) const {
    const int n = f.size();
    Poly state(x.size());
    {
      auto t = atcoder::convolution<Mint>(std::vector<Mint>(f.rbegin(), f.rend()), product[1].rev().inv(n));
      std::reverse_copy(t.begin() + n - std::min(f.size(), x.size()), t.begin() + n, state.begin());
    }
    std::vector<Mint> result(x.size());
    auto visit = [&](auto&& self, Poly a, int v, int l, int r) -> void {
      if (r - l <= block) {
        leaf(v, l, r, [&](int i, int j, Mint c) { result[i] += c * a[j]; });
        return;
      }
      a.resize(spectrum[2 * v].size());
      fps_detail::ntt(a);
      const int mid = (l + r) / 2;
      auto descend = [&](int child, int lo, int hi) {
        auto b = a.dot(spectrum[child ^ 1]);
        fps_detail::intt(b);
        const int len = hi - lo;
        std::copy(b.begin() + (r - l - len), b.begin() + (r - l), b.begin());
        b.resize(len);
        self(self, std::move(b), child, lo, hi);
      };
      descend(2 * v, l, mid);
      descend(2 * v + 1, mid, r);
    };
    visit(visit, std::move(state), 1, 0, x.size());
    return result;
  }
};
}

template <class Mint>
std::vector<Mint> multipoint_evaluation(const std::vector<Mint>& f,
                                      const std::vector<Mint>& x) {
  if (f.empty() || x.empty()) return std::vector<Mint>(x.size());
  polynomial_detail::check_size<Mint>(f.size(), x.size());
  auto n = f.size();
  while (n && f[n - 1] == Mint(0)) --n;
  if (n <= 1) return std::vector<Mint>(x.size(), f[0]);
  if (n <= 128 || x.size() <= 32) {
    std::vector<Mint> result(x.size());
    for (std::size_t i = 0; i < x.size(); ++i) {
      Mint value = 0;
      for (auto j = n; j > 0; --j) value = value * x[i] + f[j - 1];
      result[i] = value;
    }
    return result;
  }
  polynomial_detail::ProductTree<Mint> tree(x);
  const auto low = n - std::bit_floor(n);
  if (!low || low > x.size() || x.size() * 4 > n)
    return tree.evaluate({f.data(), n});
  auto result = tree.evaluate({f.data() + low, n - low});
  auto tail = tree.evaluate({f.data(), low});
  for (std::size_t i = 0; i < x.size(); ++i) result[i] = result[i] * x[i].pow(low) + tail[i];
  return result;
}
}
