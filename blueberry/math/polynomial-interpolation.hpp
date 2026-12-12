#pragma once

#include <cassert>
#include <vector>
#include "multipoint-evaluation.hpp"

namespace blueberry {
template <class Mint>
std::vector<Mint> polynomial_interpolation(const std::vector<Mint>& x,
                                         const std::vector<Mint>& y) {
  assert(x.size() == y.size());
  if (x.empty()) return {};
  polynomial_detail::check_size<Mint>(0, x.size());
  if (x.size() == 1) return y;
  using Poly = FormalPowerSeries<Mint>;
  polynomial_detail::ProductTree<Mint> tree(x);
  const auto denominator = tree.evaluate(tree.product[1].diff());
  const int n = x.size();
  std::vector<Mint> weights(n);
  Mint total = 1;
  for (int i = 0; i < n; ++i) {
    assert(denominator[i] != Mint(0));
    weights[i] = y[i] * total;
    total *= denominator[i];
  }
  total = total.inv();
  for (int i = n - 1; i >= 0; --i) {
    weights[i] *= total;
    total *= denominator[i];
  }
  auto combine = [&](auto&& self, int v, int l, int r) -> Poly {
    if (r - l <= tree.block) {
      Poly result(r - l);
      tree.leaf(v, l, r, [&](int i, int j, Mint c) { result[r - l - 1 - j] += weights[i] * c; });
      return result;
    }
    const int mid = (l + r) / 2;
    auto a = self(self, 2 * v, l, mid), b = self(self, 2 * v + 1, mid, r);
    const int z = tree.spectrum[2 * v].size();
    a.resize(z);
    b.resize(z);
    fps_detail::ntt(a);
    fps_detail::ntt(b);
    for (int i = 0; i < z; ++i)
      a[i] = a[i] * tree.spectrum[2 * v + 1][i] + b[i] * tree.spectrum[2 * v][i];
    fps_detail::intt(a);
    a.resize(r - l);
    return a;
  };
  return combine(combine, 1, 0, n);
}
}
