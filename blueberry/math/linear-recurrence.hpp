#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include <atcoder/convolution>

namespace blueberry {

template <class Mint>
std::vector<Mint> berlekamp_massey(const std::vector<Mint>& sequence) {
  std::vector<Mint> current{Mint(1)}, previous{Mint(1)};
  int degree = 0, shift = 1;
  Mint last_inverse = 1;
  for (int i = 0; i < static_cast<int>(sequence.size()); ++i) {
    Mint discrepancy = sequence[i];
    for (int j = 1; j <= degree; ++j) discrepancy += current[j] * sequence[i - j];
    if (discrepancy == Mint(0)) { ++shift; continue; }
    const Mint scale = discrepancy * last_inverse;
    std::vector<Mint> saved;
    if (degree <= i / 2) saved = current;
    if (current.size() < previous.size() + shift) current.resize(previous.size() + shift);
    for (std::size_t j = 0; j < previous.size(); ++j) current[j + shift] -= scale * previous[j];
    if (degree <= i / 2) {
      degree = i + 1 - degree;
      previous = std::move(saved);
      last_inverse = Mint(1) / discrepancy;
      shift = 1;
    } else {
      ++shift;
    }
  }
  std::vector<Mint> coefficients(degree);
  for (int j = 0; j < degree; ++j) coefficients[j] = -current[j + 1];
  return coefficients;
}

template <class Mint>
Mint linear_recurrence_kth(const std::vector<Mint>& initial,
                           const std::vector<Mint>& coefficients, std::uint64_t k) {
  static_assert(atcoder::internal::is_static_modint<Mint>::value);
  assert(initial.size() == coefficients.size());
  const std::size_t d = coefficients.size();
  if (d == 0) return Mint(0);
  if (k < d) return initial[static_cast<std::size_t>(k)];
  assert(d < static_cast<std::size_t>(std::numeric_limits<int>::max()) / 2);
  std::size_t length = 1;
  while (length < 2 * d + 1) length *= 2;
  constexpr bool can_ntt = (Mint::mod() - 1) % 128 == 0;
  const bool direct = !can_ntt || (Mint::mod() - 1) % length != 0;
  std::vector<Mint> q(d + 1);
  q[0] = 1;
  for (std::size_t j = 0; j < d; ++j) q[j + 1] = -coefficients[j];
  std::vector<Mint> p;
  if (direct || d <= 60) {
    p = initial;
    for (std::size_t i = 0; i < d; ++i)
      for (std::size_t j = 1; i + j < d; ++j) p[i + j] += initial[i] * q[j];
  } else if constexpr (can_ntt) {
    p = atcoder::convolution(initial, q);
    p.resize(d);
  }
  while (k) {
    const std::size_t n = std::min<std::uint64_t>(d + 1, (k >> 1) + 1);
    if (direct || q.size() <= 52) {
      std::vector<Mint> a(n), b(n);
      for (std::size_t i = 0; i < q.size(); ++i) {
        const Mint x = i & 1 ? -q[i] : q[i];
        for (std::size_t j = (i ^ k) & 1; j < p.size() && i + j < 2 * n; j += 2)
          a[(i + j) / 2] += p[j] * x;
        if (i < n) b[i] += q[i] * x;
        const Mint twice = x + x;
        for (std::size_t j = i & 1; j < i && i + j < 2 * n; j += 2)
          b[(i + j) / 2] += q[j] * twice;
      }
      p.swap(a);
      q.swap(b);
    } else if constexpr (can_ntt) {
      while (length / 4 >= q.size()) length /= 2;
      p.resize(length);
      q.resize(length);
      atcoder::internal::butterfly(p);
      atcoder::internal::butterfly(q);
      for (std::size_t j = 0; j < length; j += 2) {
        p[j] *= q[j + 1];
        p[j + 1] *= q[j];
        q[j / 2] = q[j] * q[j + 1];
      }
      q.resize(length / 2);
      atcoder::internal::butterfly_inv(p);
      atcoder::internal::butterfly_inv(q);
      for (std::size_t j = 0; j < n; ++j) {
        p[j] = p[2 * j + (k & 1)];
        q[j] += q[j];
      }
      p.resize(n);
      q.resize(n);
    }
    k >>= 1;
  }
  return p[0] / q[0];
}

}
