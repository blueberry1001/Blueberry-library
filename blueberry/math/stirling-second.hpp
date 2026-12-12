#pragma once

#include <bit>
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>
#include <atcoder/convolution>

namespace blueberry {

template <class Mint>
std::vector<Mint> stirling_second(int n) {
  static_assert(atcoder::internal::is_static_modint<Mint>::value);
  assert(0 <= n && n < Mint::mod());
  assert((Mint::mod() - 1) % std::bit_ceil(2 * static_cast<std::size_t>(n) + 1) == 0);
  if (n == 0) return {Mint(1)};
  if (n == 1) return {Mint(0), Mint(1)};
  std::vector<Mint> a, b;
  if (n > 61) {
    const auto z = std::bit_ceil(2 * static_cast<std::size_t>(n) - 2);
    a.reserve(z);
    b.reserve(z);
  }
  a.resize(n);
  b.resize(n);
  a[1] = 1;
  for (int p = 2; p < n; ++p) if (a[p] == Mint(0)) {
    const Mint power = Mint(p).pow(n);
    for (int i = 1, j = p; j < n; ++i, j += p) a[j] = a[i] * power;
  }
  Mint factorial = 1;
  for (int i = 2; i < n; ++i) factorial *= Mint(i);
  Mint inv = factorial.inv();
  for (int i = n - 1; i >= 0; --i) {
    a[i] *= inv;
    b[i] = (i & 1) ? -inv : inv;
    inv *= Mint(i);
  }
  b.pop_back();
  auto result = atcoder::convolution(std::move(a), std::move(b));
  result.resize(n + 1);
  result[n] = 1;
  return result;
}

}
