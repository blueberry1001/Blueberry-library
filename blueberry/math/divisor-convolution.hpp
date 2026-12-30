#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace blueberry {
namespace detail {
inline std::vector<std::uint64_t> divisor_sieve(std::size_t n) {
  if (n <= 2) return {};
  std::vector<std::uint64_t> composite((n / 2 + 63) / 64);
  composite[0] = 1;
  for (std::size_t p = 3; p <= (n - 1) / p; p += 2) {
    if ((composite[p / 128] >> (p / 2 % 64)) & 1) continue;
    for (std::size_t j = p * p / 2; j < n / 2; j += p)
      composite[j / 64] |= std::uint64_t{1} << (j % 64);
  }
  return composite;
}
template <bool Divisor, bool Inverse, bool Paired = false, class T>
void divisor_transform(std::vector<T>& a, const std::vector<std::uint64_t>& composite,
                       std::vector<T>* b = nullptr) {
  const auto n = a.size();
  if (n <= 2) return;
  auto step = [&](std::size_t p) {
    const auto count = (n - 1) / p;
    for (std::size_t j = 1; j <= count; ++j) {
      const auto i = (Divisor != Inverse) ? j : count + 1 - j;
      const auto from = Divisor ? i : i * p, to = Divisor ? i * p : i;
      if constexpr (Inverse) a[to] -= a[from];
      else {
        a[to] += a[from];
        if constexpr (Paired) (*b)[to] += (*b)[from];
      }
    }
  };
  step(2);
  for (std::size_t k = 0; k < composite.size(); ++k)
    for (auto bits = ~composite[k]; bits; bits &= bits - 1) {
      const auto p = k * 128 + 2 * std::countr_zero(bits) + 1;
      if (p >= n) return;
      step(p);
    }
}
template <bool Divisor, class T>
void divisor_convolution(std::vector<T>& a, std::vector<T>& b) {
  const auto composite = divisor_sieve(a.size());
  divisor_transform<Divisor, false, true>(a, composite, &b);
  for (std::size_t i = 1; i < a.size(); ++i) a[i] *= b[i];
  divisor_transform<Divisor, true>(a, composite);
  if (!a.empty()) a[0] = T{};
}
}
template <class T> void divisor_zeta(std::vector<T>& a) {
  detail::divisor_transform<true, false>(a, detail::divisor_sieve(a.size()));
}
template <class T> void divisor_mobius(std::vector<T>& a) {
  detail::divisor_transform<true, true>(a, detail::divisor_sieve(a.size()));
}
template <class T> void multiple_zeta(std::vector<T>& a) {
  detail::divisor_transform<false, false>(a, detail::divisor_sieve(a.size()));
}
template <class T> void multiple_mobius(std::vector<T>& a) {
  detail::divisor_transform<false, true>(a, detail::divisor_sieve(a.size()));
}
template <class T>
std::vector<T> gcd_convolution(std::vector<T> a, std::vector<T> b) {
  detail::divisor_convolution<false>(a, b);
  return a;
}
template <class T>
std::vector<T> lcm_convolution(std::vector<T> a, std::vector<T> b) {
  detail::divisor_convolution<true>(a, b);
  return a;
}
}
