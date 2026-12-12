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
  if (n <= 61) {
    std::vector<Mint> row(n + 1);
    row[0] = 1;
    for (int i = 1; i <= n; ++i) {
      for (int k = i; k; --k) row[k] = row[k - 1] + Mint(k) * row[k];
      row[0] = 0;
    }
    return row;
  }
  const auto z = std::bit_ceil(2 * static_cast<std::size_t>(n) - 2);
  std::vector<Mint> a, b;
  a.reserve(z);
  b.reserve(z);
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
