#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>
#include "blueberry/math/prime-sieve.hpp"

using namespace std;
using blueberry::PrimeSieve;

template<class Sieve>
int count_through(const Sieve& sieve, int x) {
  if constexpr (requires { sieve.prime_count(x); }) return sieve.prime_count(x);
  const auto& p = sieve.primes();
  return static_cast<int>(upper_bound(p.begin(), p.end(), x) - p.begin());
}

template<class F>
void measure(const string& name, int calls, F run) {
  auto start = chrono::steady_clock::now();
  auto cpu = clock();
  uint64_t hash = run();
  auto seconds = double(clock() - cpu) / CLOCKS_PER_SEC;
  auto wall = chrono::duration<double>(chrono::steady_clock::now() - start).count();
  cout << name << ' ' << calls << ' ' << fixed << setprecision(3) << seconds * 1e9 / calls << ' '
       << wall * 1e9 / calls << ' ' << hash << '\n';
}

int main() {
  for (int n : {0, 8, 64, 1024, 100000, 1048575, 1048576, 1048577, 10000000, 100000000, 500000000}) {
    int calls = max(1, 5000000 / max(32, n));
    measure("build-" + to_string(n), calls, [&] {
      uint64_t hash = 0;
      for (int i = 0; i < calls; ++i) {
        PrimeSieve sieve(n);
        const auto& p = sieve.primes();
        hash = hash * 1000003 + p.size();
        if (!p.empty()) hash = hash * 1000003 + p.back();
      }
      return hash;
    });
  }
  mt19937_64 rng(20261212);
  for (int n : {64, 1000000, 10000000, 100000000}) {
    PrimeSieve sieve(n);
    vector<int> query(1000000);
    for (auto& x : query) x = rng() % (n + 1);
    for (string kind : {"mixed", "even", "odd"}) {
      auto values = query;
      if (kind == "even") for (auto& x : values) x &= ~1;
      if (kind == "odd") for (auto& x : values) x = x == n ? n - 1 : x | 1;
      measure(kind + "-" + to_string(n), static_cast<int>(values.size()), [&] {
        uint64_t hash = 0;
        for (int x : values) hash += sieve.is_prime(x);
        return hash;
      });
    }
    query.resize(200000);
    measure("count-" + to_string(n), static_cast<int>(query.size()), [&] {
      uint64_t hash = 0;
      for (int x : query) hash = hash * 1000003 + count_through(sieve, x);
      return hash;
    });
  }
}
