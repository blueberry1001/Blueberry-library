#include <array>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>
#include "blueberry/math/discrete-log.hpp"
#include "blueberry/math/tetration-mod.hpp"

using namespace std;
using U = uint64_t;
using Query = array<U, 3>;

U next_prime(U a) {
  if (!(a & 1)) ++a;
  while (!atcoder::internal::is_prime_constexpr(int(a))) a += 2;
  return a;
}

U power(U x, U k, U m) {
  U r = 1;
  for (; k; k >>= 1, x = x*x % m) if (k & 1) r = r*x % m;
  return r;
}

template<class F>
void measure(const char* name, int rounds, const vector<Query>& data, F fn) {
  uint64_t hash = 0;
  const auto start = chrono::steady_clock::now();
  const auto cpu = clock();
  for (int i = 0; i < rounds; ++i)
    for (auto [a, b, m] : data) hash = hash * 1000003 + fn(a, b, m);
  const double seconds = double(clock() - cpu) / CLOCKS_PER_SEC;
  const double elapsed = chrono::duration<double>(chrono::steady_clock::now() - start).count();
  const auto count = rounds * data.size();
  cout << name << ' ' << count << ' ' << fixed << setprecision(3) << seconds * 1e9 / count << ' '
       << elapsed * 1e9 / count << ' ' << hash << '\n';
}

int main() {
  mt19937_64 rng(20261212);
  enum Log { mixed, prime, prime_yes, safe_yes, small_log, yes, impossible, period_two, first };
  auto dl = [&](const char* name, U fixed_mod, Log mode, int rounds) {
    vector<Query> data;
    for (int i = 0; i < 100; ++i) {
      U m = fixed_mod ? fixed_mod : 800000000 + rng() % 200000000;
      if (mode == prime || mode == prime_yes) m = next_prime(m);
      if (mode == safe_yes) {
        U p = next_prime(m / 2);
        while (!atcoder::internal::is_prime_constexpr(int(2*p+1))) p = next_prime(p+2);
        m = 2*p+1;
      }
      U a = rng() % m, b = rng() % m;
      if (mode == prime_yes || mode == safe_yes || mode == yes || mode == small_log)
        b = power(a, rng() % (mode == small_log ? 512 : m), m);
      if (mode == impossible) a &= ~1ULL, b |= 1;
      if (mode == period_two) a = m - 1, b = 2;
      if (mode == first) b = a;
      data.push_back({a, b, m});
    }
    measure(name, rounds, data, [](U a, U b, U m) { return blueberry::discrete_log(a, b, m).value_or(-1); });
  };
  dl("dl-small", 97, mixed, 500);
  dl("dl-random", 0, mixed, 20);
  dl("dl-randomyes", 0, yes, 10);
  dl("dl-prime", 0, prime, 3);
  dl("dl-primeyes", 0, prime_yes, 3);
  dl("dl-safeyes", 0, safe_yes, 1);
  dl("dl-short", 0, small_log, 50);
  dl("dl-998", 998244353, yes, 10);
  dl("dl-MAX", 2147483647, yes, 5);
  dl("dl-even", 999999990, impossible, 1000);
  dl("dl-2k", 1U << 30, yes, 20);
  dl("dl-mid", 65537, yes, 20);
  dl("dl-semiprime", 46337ULL * 46327, yes, 3);
  dl("dl-period2", 998244353, period_two, 2500);
  dl("dl-one", 998244353, first, 2500);

  enum Tower { random_values, small, low_height, even_base, odd_base, wide };
  auto tr = [&](const char* name, U fixed_mod, Tower mode, int rounds) {
    vector<Query> data;
    for (int i = 0; i < 1000; ++i) {
      U a = rng() % 1000000001, h = rng() % 1000000001;
      U m = fixed_mod ? fixed_mod : rng() % 1000000000 + 1;
      if (mode == small) a %= 10, h %= 10, m = m % 10 + 1;
      if (mode == low_height) h %= 5;
      if (mode == even_base) a &= ~1ULL;
      if (mode == odd_base) a |= 1;
      if (mode == wide) a = rng(), h = rng(), m = rng() % 4294967295ULL + 1;
      data.push_back({a, h, m});
    }
    measure(name, rounds, data, [](U a, U b, U m) { return blueberry::tetration_mod(a, b, m); });
  };
  tr("tr-small", 0, small, 200);
  tr("tr-random", 0, random_values, 3);
  tr("tr-998", 998244353, random_values, 3);
  tr("tr-1e9", 1000000000, random_values, 4);
  tr("tr-even", 1U << 31, even_base, 100);
  tr("tr-odd", 1U << 31, odd_base, 3);
  tr("tr-short", 0, low_height, 8);
  tr("tr-full", 0, wide, 3);
  tr("tr-65537", 65537, random_values, 5);
  tr("tr-prime-short", 4294967291, low_height, 8);
  tr("tr-max", 4294967295, random_values, 3);
}
