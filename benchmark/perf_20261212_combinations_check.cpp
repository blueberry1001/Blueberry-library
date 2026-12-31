#include "blueberry/math/combinations.hpp"
#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>
#include <atcoder/modint>

struct Field {
  inline static int inversions = 0;
  int value;
  Field(int x = 0) : value((x % 257 + 257) % 257) {}
  Field operator*(Field x) const { return value * x.value; }
  Field inv() {
    ++inversions;
    for (int i = 1; i < 257; ++i) if (value * i % 257 == 1) return i;
    std::abort();
  }
};

template<class T>
void test(int limit, std::uint64_t mod, std::uint64_t seed) {
  std::mt19937_64 rng(seed);
  auto value = [](T x) -> std::uint64_t {
    if constexpr (std::is_same_v<T, Field>) return x.value;
    else return x.val();
  };
  auto check = [&](const char* op, int n, int k, std::uint64_t expected, std::uint64_t got) {
    if (got == expected) return;
    std::cerr << "seed=" << seed << " mod=" << mod << " limit=" << limit << " op=" << op
              << " n=" << n << " k=" << k << " expected=" << expected << " got=" << got << '\n';
    std::exit(1);
  };
  Field::inversions = 0;
  const blueberry::Combinations<T> c(limit);
  check("limit", 0, 0, limit, c.limit());
  for (auto [n,k] : {std::pair{INT_MIN,0}, {INT_MAX,-1}, {0,INT_MIN}, {limit+1,INT_MAX}, {limit,limit+1}}) {
    check("invalid C", n, k, 0, value(c.C(n,k)));
    check("invalid P", n, k, 0, value(c.P(n,k)));
  }
  std::vector<std::uint64_t> row(129);
  row[0] = 1;
  std::uint64_t fact = 1;
  for (int n = 0; n <= limit; ++n) {
    if (n) fact = fact * n % mod;
    check("fact", n, 0, fact, value(c.fact(n)));
    check("inv_fact", n, 0, 1, fact * value(c.inv_fact(n)) % mod);
    if (n > 128) continue;
    for (int k = n; k; --k) row[k] = (row[k] + row[k-1]) % mod;
    std::uint64_t p = 1;
    for (int k = 0; k <= n; ++k) {
      check("C", n, k, row[k], value(c.C(n,k)));
      check("P", n, k, p, value(c.P(n,k)));
      p = p * (n-k) % mod;
    }
  }
  auto copy = c;
  auto moved = std::move(copy);
  copy = c;
  moved = std::move(copy);
  for (int i = 0; i < 32; ++i) {
    const int n = i ? rng() % (limit+1) : limit;
    const int k = std::min(n, int(rng() % 40));
    std::uint64_t p = 1, f = 1;
    for (int j = 0; j < k; ++j) {
      p = p * (n-j) % mod;
      f = f * (j+1) % mod;
    }
    check("moved P", n, k, p, value(moved.P(n,k)));
    check("moved C", n, k, p, value(moved.C(n,k)) * f % mod);
    check("symmetric C", n, k, p, value(c.C(n,n-k)) * f % mod);
  }
  if constexpr (std::is_same_v<T, Field>) check("inv calls", limit, 0, 1, Field::inversions);
}

int main(int argc, char** argv) {
  const auto seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20261212;
  for (int n : {0,1,2,3,4,5,7,8,9,31,32,33,63,64,65,127,128,129,255,256}) test<Field>(n,257,seed);
  using D = atcoder::dynamic_modint<7>;
  for (int mod : {2,3,5,17,257,65537,1000000009,INT_MAX}) {
    D::set_mod(mod);
    const int limit = std::min(mod - 1, 65536);
    test<D>(limit,mod,seed);
    test<D>(limit-1,mod,seed);
  }
  D::set_mod(49);
  test<D>(6,49,seed);
  test<atcoder::static_modint<121>>(10,121,seed);
  test<atcoder::static_modint<65537>>(65536,65537,seed);
  test<atcoder::static_modint<INT_MAX>>(65535,INT_MAX,seed);
  test<atcoder::modint998244353>(65537,998244353,seed);
  test<atcoder::modint1000000007>(65536,1000000007,seed);
}
