#include "blueberry/math/linear-recurrence.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

using U = std::uint64_t;
using V = std::vector<unsigned>;
using namespace std;

template<unsigned mod>
unsigned reference(const V& a, const V& c, U k) {
  const int d = int(a.size());
  if (!d) return 0;
  if (k <= U(4*d+8)) {
    auto b = a;
    for (int i = d; i <= int(k); ++i) {
      unsigned next = 0;
      for (int j = 0; j < d; ++j) next = (next + U(c[j]) * b[i-1-j]) % mod;
      b.push_back(next);
    }
    return b[k];
  }
  V r(d), t(2*d);
  r[0] = 1;
  for (int bit = int(bit_width(k)) - 1; bit >= 0; --bit) {
    const int offset = (k >> bit) & 1;
    fill(t.begin(), t.end(), 0);
    for (int i = 0; i < d; ++i) if (r[i])
      for (int j = 0; j < d; ++j) {
        auto& x = t[i+j+offset];
        x = (x + U(r[i]) * r[j]) % mod;
      }
    for (int i = 2*d-1; i >= d; --i) if (t[i])
      for (int j = 0; j < d; ++j) {
        auto& x = t[i-j-1];
        x = (x + U(t[i]) * c[j]) % mod;
      }
    copy_n(t.begin(), d, r.begin());
  }
  unsigned x = 0;
  for (int i = 0; i < d; ++i) x = (x + U(r[i]) * a[i]) % mod;
  return x;
}

template<int mod>
int run(U seed) {
  using Mint = atcoder::static_modint<mod>;
  mt19937_64 rng(seed);
  int total = 0;
  for (int d : {0,1,2,3,7,8,15,16,17,31,32,33,50,51,52,53,54,58,59,60,61,62,63,64,65,101,102,103,104,105,106,119,120,121,127,128,129}) {
    for (int mode = 0; mode < 6; ++mode) {
      V a(d), c(d);
      for (auto& v : a) v = rng() % mod;
      for (auto& v : c) v = rng() % mod;
      if (mode == 1) fill(c.begin() + d/2, c.end(), 0);
      if (mode == 2 || mode == 3) fill(c.begin(), c.end(), 0);
      if (mode == 3 && d) c.back() = mod - 1;
      if (mode == 4) fill(a.begin(), a.end(), 0);
      if (mode == 5) {
        fill(a.begin(), a.end(), mod - 1);
        fill(c.begin(), c.end(), mod - 1);
      }
      vector<Mint> initial(a.begin(),a.end()), coeff(c.begin(),c.end());
      const auto original = initial, before = coeff;
      const U n = d;
      const vector<U> idx{0, n ? n-1 : 0, n, n+1, n ? 2*n-1 : 0, 2*n, 3*n+2, 4*n+3,
                          rng(), U(1) << 63, 1000000000000000000ULL, UINT64_MAX-1, UINT64_MAX};
      for (U k : idx) {
        const unsigned expected = reference<mod>(a,c,k);
        const unsigned got = blueberry::linear_recurrence_kth(initial,coeff,k).val();
        if (expected != got || initial != original || coeff != before) {
          cerr << "seed=" << seed << " mod=" << mod << " d=" << d << " mode=" << mode
               << " k=" << k << " expected=" << expected << " got=" << got << '\n';
          exit(1);
        }
        ++total;
      }
    }
  }
  cout << "seed=" << seed << " mod=" << mod << " cases=" << total << endl;
  return total;
}

int main(int argc,char** argv) {
  const U seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 20261212;
  int total = 0;
  total += run<2>(seed);
  total += run<3>(seed);
  total += run<17>(seed);
  total += run<257>(seed);
  total += run<1000000007>(seed);
  total += run<998244353>(seed);
  total += run<641>(seed);
  total += run<193>(seed);
  total += run<2147483647>(seed);
  cout << "PASS " << total << endl;
}
