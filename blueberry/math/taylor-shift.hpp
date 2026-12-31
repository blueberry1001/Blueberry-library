#pragma once

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>
#include <atcoder/convolution>

namespace blueberry {

template <class Mint>
std::vector<Mint> taylor_shift(const std::vector<Mint>& f, Mint c) {
  static_assert(atcoder::internal::is_static_modint<Mint>::value);
  std::size_t n = f.size();
  if (!n) return {};
  assert(n <= static_cast<std::size_t>(Mint::mod()));
  assert((Mint::mod() - 1) % std::bit_ceil(2 * n - 1) == 0);
  if (c == Mint(0)) return f;
  while (n && f[n - 1] == Mint(0)) --n;
  if (n <= 1) return f;
  if (n <= 61) {
    auto result = f;
    for (auto i = n - 1; i; --i)
      for (auto j = i - 1; j + 1 < n; ++j) result[j] += c * result[j + 1];
    return result;
  }
  const auto z = std::bit_ceil(2 * n - 2);
  std::vector<Mint> a, b;
  a.reserve(z);
  b.reserve(z);
  a.resize(n - 1);
  b.resize(n);
  Mint fact = 1, power = 1;
  b[0] = 1;
  for (std::size_t i = 1; i < n; ++i) {
    fact *= Mint(i);
    a[n - 1 - i] = f[i] * fact;
    power *= c;
    b[i] = power;
  }
  const Mint inv_fact = fact.inv();
  Mint inv = inv_fact;
  for (auto i = n; i; --i) {
    b[i - 1] *= inv;
    inv *= Mint(i - 1);
  }
  auto result = atcoder::convolution(std::move(a), std::move(b));
  result.resize(n);
  inv = inv_fact;
  for (std::size_t i = 0; i < n; ++i) {
    result[i] *= inv;
    inv *= Mint(n - 1 - i);
  }
  std::reverse(result.begin(), result.end());
  result[0] += f[0];
  result.resize(f.size());
  return result;
}

}
