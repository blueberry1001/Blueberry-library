#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sys/resource.h>
#include <vector>
#include "blueberry/math/prime-sieve.hpp"
using namespace std;
using U = uint64_t;

void mem(const char* label) {
  rusage r{};
  getrusage(RUSAGE_SELF, &r);
  cerr << label << " maxrss_kib=" << r.ru_maxrss << " user_cpu_s=" << r.ru_utime.tv_sec + r.ru_utime.tv_usec * 1e-6 << '\n';
}

template<class S>
void exhaustive(int n) {
  const U end = U(n) + 1;
  S sieve(n);
  const auto& primes = sieve.primes();
  if (sieve.limit() != n) exit(1);
  cerr << "n=" << n << " advertised_count=" << primes.size() << " capacity=" << primes.capacity() << '\n';
  mem("after_sieve");
  vector<U> trial;
  for (U i = 2; i * i < end; ++i) {
    bool ok = true;
    for (auto p : trial) {
      if (p * p > i) break;
      if (i % p == 0) { ok = false; break; }
    }
    if (ok) trial.push_back(i);
  }

  constexpr U block = 1 << 20;
  vector<unsigned char> prime(block);
  U count = 0, sum = 0;
  for (U l = 0; l < end; l += block) {
    const U r = min(l + block, end);
    fill(prime.begin(), prime.end(), 1);
    if (l == 0) prime[0] = prime[1] = 0;
    for (auto p : trial) {
      if (p * p >= r) break;
      for (U j = max(p * p, ((l + p - 1) / p) * p); j < r; j += p) prime[j - l] = 0;
    }
    for (U i = l; i < r; ++i) {
      const auto x = static_cast<int>(i);
      const bool expected = prime[i-l];
      if (sieve.is_prime(x) != expected) {
        cerr << "is_prime mismatch x=" << x << " expected=" << expected << '\n';
        exit(1);
      }
      if (expected) {
        if (count >= primes.size() || primes[count] != x) {
          cerr << "list mismatch index=" << count << " expected=" << x << '\n';
          exit(1);
        }
        ++count;
        sum += i;
      }
      if constexpr (requires { sieve.prime_count(x); }) {
        const auto got = sieve.prime_count(x);
        if (got != static_cast<int>(count)) {
          cerr << "count mismatch x=" << x << " expected=" << count << " got=" << got << '\n';
          exit(1);
        }
      }
    }
    if (r % (U(1) << 29) == 0) cerr << "checked_through=" << r - 1 << " count=" << count << '\n';
  }
  if (count != primes.size()) exit(1);
  cerr << "verified_x=" << end << " primes=" << count << " sum=" << sum << '\n';
  mem("verified");
}
int main(int argc, char** argv) {
  exhaustive<blueberry::PrimeSieve>(argc > 1 ? atoi(argv[1]) : numeric_limits<int>::max());
}
