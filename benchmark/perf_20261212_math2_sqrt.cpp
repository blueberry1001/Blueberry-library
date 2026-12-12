#include <array>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <random>
#include <utility>
#include <vector>
#include "blueberry/math/mod-sqrt.hpp"

using namespace std;
using I = int64_t;

bool prime(I n) {
  for (I d = 2; d * d <= n; ++d) if (n % d == 0) return false;
  return n >= 2;
}

I power(I a, I k, I p) {
  I t = 1;
  for (; k; k >>= 1, a = a * a % p) if (k & 1) t = t * a % p;
  return t;
}

int main() {
  mt19937_64 rng(20261212);
  constexpr array<I, 11> tiny{2, 3, 5, 7, 11, 13, 17, 29, 41, 73, 257};
  vector<I> primes;
  while (primes.size() < 4096) {
    I p = 3 + rng() % 2147483645;
    if (prime(p)) primes.push_back(p);
  }
  enum Kind { mixed, square, nonsquare, zero, one, minus_one };
  auto run = [&](const char* name, I fixed_mod, Kind kind, int repeats) {
    vector<pair<I, I>> queries;
    for (size_t i = 0; i < primes.size(); ++i) {
      I p = fixed_mod > 0 ? fixed_mod : fixed_mod < 0 ? tiny[i % tiny.size()] : primes[i];
      I a = static_cast<I>(rng());
      if (kind == square || kind == nonsquare) {
        a = 1 + rng() % (p - 1);
        a = a * a % p;
        if (kind == nonsquare) {
          I z = 2;
          while (power(z, p / 2, p) == 1) ++z;
          a = a * z % p;
        }
      }
      if (kind == zero) a = 0;
      if (kind == one) a = 1;
      if (kind == minus_one) a = -1;
      queries.emplace_back(a, p);
    }
    uint64_t hash = 0;
    auto start = chrono::steady_clock::now();
    auto cpu = clock();
    for (int i = 0; i < repeats; ++i)
      for (auto [a, p] : queries) hash = hash * 1000003 + blueberry::mod_sqrt(a, p).value_or(-1);
    const auto seconds = double(clock() - cpu) / CLOCKS_PER_SEC;
    const auto wall = chrono::duration<double>(chrono::steady_clock::now() - start).count();
    const auto count = repeats * queries.size();
    cout << name << ' ' << count << ' ' << fixed << setprecision(3) << seconds * 1e9 / count << ' '
         << wall * 1e9 / count << ' ' << hash << '\n';
  };
  run("tiny", -1, mixed, 80);
  run("mod-2", 2, mixed, 400);
  run("zero", 998244353, zero, 400);
  run("one", 998244353, one, 6);
  run("random", 0, mixed, 10);
  run("squares", 0, square, 6);
  run("nonsquares", 0, nonsquare, 16);
  run("p998", 998244353, mixed, 5);
  run("sq998", 998244353, square, 3);
  run("rej998", 998244353, nonsquare, 16);
  run("p65537", 65537, mixed, 10);
  run("int32-max", 2147483647, mixed, 14);
  run("p2013", 2013265921, mixed, 4);
  run("p1007", 1000000007, mixed, 13);
  run("p1009", 1000000009, mixed, 10);
  run("first-43", 2147429881, square, 2);
  run("minus-one", 2013265921, minus_one, 6);
}
