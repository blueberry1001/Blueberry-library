#pragma once

#include <algorithm>
#include <bit>
#include <cassert>
#include <climits>
#include <cstddef>
#include <vector>
#include <atcoder/convolution>

namespace blueberry {
template <class Mint>
std::vector<Mint> sample_point_shift(const std::vector<Mint>& y, Mint start, int count) {
  static_assert(atcoder::internal::is_static_modint<Mint>::value);
  assert(count >= 0 && y.size() <= static_cast<std::size_t>((INT_MAX - count) / 2));
  const int n = static_cast<int>(y.size());
  int s = start.val();
  if (!n || !count) return std::vector<Mint>(count);
  if (n == 1) return std::vector<Mint>(count, y[0]);
  if (count <= n - s) return {y.begin() + s, y.begin() + s + count};
  std::vector<Mint> result(count), invfact(n, Mint(1)), weight(n);
  for (int i = 1; i < n; ++i) invfact[i] = invfact[i - 1] * Mint(i);
  invfact[n - 1] = invfact[n - 1].inv();
  for (int i = n - 1; i; --i) invfact[i - 1] = invfact[i] * Mint(i);
  for (int i = 0; i < n; ++i) {
    weight[i] = y[i] * invfact[i] * invfact[n - 1 - i];
    if ((n - 1 - i) & 1) weight[i] = -weight[i];
  }
  for (int done = 0; done < count;) {
    if (s < n) {
      const int known = std::min(count - done, n - s);
      std::copy_n(y.begin() + s, known, result.begin() + done);
      done += known;
      s += known;
      continue;
    }
    const int length = std::min(count - done, Mint::mod() - s);
    const int k = n + length - 1;
    const bool direct = std::min(n, length) <= 60;
    const int z = direct ? k : std::bit_ceil(static_cast<unsigned>(k));
    assert(direct || (Mint::mod() - 1) % z == 0);
    std::vector<Mint> inverse(z);
    Mint product = 1;
    for (int i = 0; i < k; ++i) {
      inverse[i] = product;
      product *= Mint(s - n + 1 + i);
    }
    std::copy_n(inverse.begin() + n, length - 1, result.begin() + done);
    result[done + length - 1] = product;
    Mint suffix = product.inv();
    for (int i = k - 1; i >= 0; --i) {
      inverse[i] *= suffix;
      suffix *= Mint(s - n + 1 + i);
      if (i < length) result[done + i] *= suffix;
    }
    if (direct) {
      for (int i = 0; i < length; ++i) {
        Mint a = 0, b = 0;
        for (int j = 1; j < n; j += 2) {
          a += weight[j - 1] * inverse[n + i - j];
          b += weight[j] * inverse[n - 1 + i - j];
        }
        if (n & 1) a += weight[n - 1] * inverse[i];
        result[done + i] *= a + b;
      }
    } else {
      std::vector<Mint> w(z);
      std::copy(weight.begin(), weight.end(), w.begin());
      atcoder::internal::butterfly(w);
      atcoder::internal::butterfly(inverse);
      for (int i = 0; i < z; ++i) w[i] *= inverse[i];
      atcoder::internal::butterfly_inv(w);
      const Mint scale = -Mint(Mint::mod() / z);
      for (int i = 0; i < length; ++i) result[done + i] *= w[n - 1 + i] * scale;
    }
    done += length;
    s = 0;
  }
  return result;
}
}
