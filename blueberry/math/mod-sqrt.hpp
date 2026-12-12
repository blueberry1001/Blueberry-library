#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>

namespace blueberry {

inline std::optional<std::int64_t> mod_sqrt(std::int64_t a, std::int64_t prime_mod) {
  const std::int64_t p = prime_mod;
  a %= p;
  if (a < 0) a += p;
  if (a < 2) return a;
  auto power = [p](std::int64_t x, std::int64_t exponent) {
    std::int64_t result = 1;
    for (; exponent; exponent >>= 1, x = x * x % p)
      if (exponent & 1) result = result * x % p;
    return result;
  };
  if (p % 4 == 3) {
    const auto root = power(a, (p + 1) / 4);
    if (root * root % p != a) return std::nullopt;
    return std::min(root, p - root);
  }
  auto nonresidue = [p]() -> std::int64_t {
    if (p % 8 == 5) return 2;
    for (std::uint32_t z = 3; ; z += 2) {
      std::uint32_t x = z, y = static_cast<std::uint32_t>(p);
      bool negative = false;
      while (x > 1) {
        if (x & 1) {
          negative ^= x % 4 == 3 && y % 4 == 3;
          const auto r = y % x;
          y = x;
          x = r;
        } else {
          negative ^= y % 8 == 3 || y % 8 == 5;
          x >>= 1;
        }
      }
      if (negative) return z;
    }
  };
  std::int64_t odd = p - 1;
  int twos = 0;
  while (!(odd & 1)) odd >>= 1, ++twos;
  const auto t = power(a, odd / 2);
  std::int64_t root = t * a % p, residue = root * t % p, c = 0;
  while (residue != 1) {
    int exponent = 1;
    for (std::int64_t x = residue; x != p - 1; x = x * x % p)
      if (++exponent == twos) return std::nullopt;
    if (!c) c = power(nonresidue(), odd);
    for (int i = exponent + 1; i < twos; ++i) c = c * c % p;
    root = root * c % p;
    c = c * c % p;
    residue = residue * c % p;
    twos = exponent;
  }
  return std::min(root, p - root);
}

}
