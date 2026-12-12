#pragma once

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <limits>
#include <vector>

namespace blueberry {

template <class T>
std::vector<T> subset_convolution(const std::vector<T>& a, const std::vector<T>& b) {
  const std::size_t n = a.size();
  if (n == 0) return {};
  if constexpr (requires(T& sum, const T& x, const T& y) { sum += x * y; }) {
    if (n <= 128) {
      std::vector<T> result(n);
      for (std::size_t mask = 0; mask < n; ++mask) {
        T value{};
        for (std::size_t part = mask;; part = (part - 1) & mask) {
          value += a[part] * b[mask ^ part];
          if (part == 0) break;
        }
        result[mask] = value;
      }
      return result;
    }
  }
  const int bits = std::countr_zero(n), ranks = bits + 1;
  assert(n <= std::numeric_limits<std::size_t>::max() / static_cast<std::size_t>(ranks));
  std::vector<T> f(n * ranks), g(n * ranks);
  std::vector<unsigned char> count(n);
  for (std::size_t mask = 0; mask < n; ++mask) {
    const int rank = count[mask >> 1] + (mask & 1);
    count[mask] = rank;
    f[mask * ranks + rank] = a[mask]; g[mask * ranks + rank] = b[mask];
    for (std::size_t half = 1; mask & half; half <<= 1) {
      const std::size_t start = mask + 1 - 2 * half;
      for (std::size_t i = start; i < start + half; ++i) {
        const std::size_t from = i * ranks, to = (i + half) * ranks;
        for (int k = count[start]; k <= count[i]; ++k) {
          f[to + k] += f[from + k]; g[to + k] += g[from + k];
        }
      }
    }
  }
  for (std::size_t mask = 0; mask < n; ++mask) {
    const int rank = count[mask];
    const std::size_t base = mask * ranks;
    for (int k = std::min(bits, 2 * rank); k >= rank; --k) {
      T value{};
      for (int j = k - rank; j <= rank; ++j)
        value += f[base + j] * g[base + k - j];
      f[base + k] = value;
    }
    for (std::size_t half = 1; mask & half; half <<= 1) {
      const std::size_t start = mask + 1 - 2 * half;
      for (std::size_t i = start; i < start + half; ++i) {
        const std::size_t from = i * ranks, to = (i + half) * ranks;
        const int r = count[i];
        for (int k = r + 1; k <= r + std::min(r, ranks - rank); ++k)
          f[to + k] -= f[from + k];
      }
    }
  }
  std::vector<T>().swap(g);
  std::vector<T> result(n);
  for (std::size_t mask = 0; mask < n; ++mask) result[mask] = f[mask * ranks + count[mask]];
  return result;
}
}
