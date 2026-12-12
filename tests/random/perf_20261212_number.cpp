#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include "blueberry/math/discrete-log.hpp"
#include "blueberry/math/tetration-mod.hpp"

using U = std::uint64_t;

U power(U x, U k, U m) {
  U r = 1;
  for (x %= m; k; k >>= 1, x = x*x % m) if (k & 1) r = r*x % m;
  return r;
}

U odd_tower(U x, U height, U m) {
  if (m == 1) return 0;
  if (height == 0) return 1;
  return power(x, odd_tower(x, height-1, m/2), m);
}

int main(int argc, char** argv) {
  const U seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20261212;
  std::mt19937_64 rng(seed);
  auto check = [&](const char* op, U a, U b, U m, U want, U got) {
    if (want == got) return;
    std::cerr << "seed=" << seed << " op=" << op << " input=" << a << ' ' << b << ' ' << m
              << " expected=" << want << " actual=" << got << '\n';
    std::exit(1);
  };
  auto logarithm = [&](U a, U e, U m) {
    U b = power(a, e, m);
    check("discrete_log", a, b, m, e, blueberry::discrete_log(a, b, m).value_or(-1));
  };
  for (U e : {1, 2, 3, 4, 5, 507, 508, 509, 510, 511, 512, 513, 514, 515, 516, 65537}) {
    logarithm(3, e, 998244353);
    logarithm(5, e, 1000000007);
  }
  for (int i = 0; i < 100; ++i) logarithm(3, rng() % 998244352, 998244353);
  for (U m = 2; m <= (1ULL << 31); m *= 2) {
    for (U h : {3ULL, 4ULL, 5ULL, 6ULL, 31ULL, ~0ULL}) {
      U a = rng() | 1;
      check("tetration_mod", a, h, m, odd_tower(a, h, m), blueberry::tetration_mod(a, h, m));
      if (h >= 5) check("tetration_mod", 2, h, m, 0, blueberry::tetration_mod(2, h, m));
    }
  }
  for (auto m : {31U*31, 37U*37, 251U*251, 257U*257, (1U<<24)-1, 1U<<24, (1U<<24)+1,
                 65521U*65519, 4294967291U, 4294967295U}) {
    for (U a = 2; a <= 15; ++a) {
      U e = 1;
      for (U i = 0; i < a; ++i) e *= a;
      check("tetration_mod", a, 3, m, power(a, e, m), blueberry::tetration_mod(a, 3, m));
    }
  }
}
