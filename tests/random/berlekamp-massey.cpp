#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

#include "blueberry/math/linear-recurrence.hpp"

using namespace std;

template<int P> struct Field {
  int value;
  static inline int divisions = 0;
  Field(int x = 0) : value((x % P + P) % P) {}
  Field& operator+=(Field x) { value = (value + x.value) % P; return *this; }
  Field& operator-=(Field x) { value = (value - x.value + P) % P; return *this; }
  friend Field operator*(Field a, Field b) { return Field(a.value * b.value); }
  friend Field operator/(Field a, Field b) {
    if (b.value == 0) abort();
    ++divisions;
    for (int k = 1; k < P; ++k) if (b.value * k % P == 1) return a * Field(k);
    abort();
  }
  Field operator-() const { return Field(-value); }
  friend bool operator==(Field a, Field b) { return a.value == b.value; }
  friend bool operator!=(Field a, Field b) { return !(a == b); }
};

void require(bool condition, unsigned long long seed, int trial, const char* message) {
  if (condition) return;
  cerr << "seed=" << seed << " trial=" << trial << " operation=" << message << '\n';
  exit(1);
}

template<class M> bool fits_degree(const vector<M>& s, int d) {
  const int rows = static_cast<int>(s.size()) - d;
  vector<vector<M>> a(rows, vector<M>(d + 1));
  for (int i = 0; i < rows; ++i) {
    for (int j = 0; j < d; ++j) a[i][j] = s[i + d - j - 1];
    a[i][d] = s[i + d];
  }
  int r = 0;
  for (int c = 0; c < d && r < rows; ++c) {
    int p = r;
    while (p < rows && a[p][c] == M(0)) ++p;
    if (p == rows) continue;
    swap(a[p], a[r]);
    const M inverse = M(1) / a[r][c];
    for (int j = c; j <= d; ++j) a[r][j] = a[r][j] * inverse;
    for (int i = r + 1; i < rows; ++i) {
      const M scale = a[i][c];
      for (int j = c; j <= d; ++j) a[i][j] -= scale * a[r][j];
    }
    ++r;
  }
  for (int i = r; i < rows; ++i) if (a[i][d] != M(0)) return false;
  return true;
}

template<class M> void check(const vector<M>& sequence, unsigned long long seed, int trial) {
  const auto coefficients = blueberry::berlekamp_massey(sequence);
  int minimum = 0;
  while (!fits_degree(sequence, minimum)) ++minimum;
  require(static_cast<int>(coefficients.size()) == minimum, seed, trial, "minimal degree");
  for (int i = minimum; i < static_cast<int>(sequence.size()); ++i) {
    M value = 0;
    for (int j = 0; j < minimum; ++j) value += coefficients[j] * sequence[i - j - 1];
    require(value == sequence[i], seed, trial, "recurrence");
  }
}

template<class Mint>
void check_kth_boundaries(uint64_t seed) {
  mt19937_64 rng(seed);
  for (int d : {1, 2, 3, 8, 50, 51, 52, 53, 58, 59, 60, 61, 63, 64, 65, 119, 120, 121, 127, 128, 129, 255, 256, 257}) {
    vector<Mint> a(d), c(d);
    for (auto& x : a) x = rng();
    for (auto& x : c) x = rng();
    c.back() = -1;
    auto check = [&](uint64_t k, Mint expected) {
      const auto actual = blueberry::linear_recurrence_kth(a, c, k);
      if (actual == expected) return;
      cerr << "seed=" << seed << " mod=" << Mint::mod() << " d=" << d << " k=" << k
           << " expected=" << expected.val() << " actual=" << actual.val() << '\n';
      exit(1);
    };
    check(d - 1, a.back());
    auto v = a;
    for (int i = d; i <= 4 * d + 1; ++i) {
      Mint x = 0;
      for (int j = 0; j < d; ++j) x += c[j] * v[i - j - 1];
      v.push_back(x);
    }
    for (int k : {d, d + 1, 2 * d - 1, 2 * d, 4 * d + 1}) check(k, v[k]);
    fill(c.begin(), c.end(), Mint(0));
    c.back() = 5;
    for (uint64_t k : {uint64_t(rng()), UINT64_MAX - 1, UINT64_MAX})
      check(k, a[k % d] * c.back().pow((k / d) % (Mint::mod() - 1)));
  }
}

int main(int argc, char** argv) {
  const auto seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 1;
  mt19937_64 random(seed);
  for (int n = 0; n <= 9; ++n) for (int mask = 0; mask < (1 << n); ++mask) {
    vector<Field<2>> sequence(n);
    for (int i = 0; i < n; ++i) sequence[i] = (mask >> i) & 1;
    check(sequence, seed, mask);
  }
  for (int trial = 0; trial < 500; ++trial) {
    vector<Field<7>> sequence(random() % 25);
    for (auto& x : sequence) x = random() % 7;
    check(sequence, seed, trial);
  }
  vector<Field<7>> zero(300), sequence(300);
  Field<7>::divisions = 0;
  require(blueberry::berlekamp_massey(zero).empty(), seed, 0, "zero sequence");
  require(Field<7>::divisions == 0, seed, 0, "zero divisions");
  for (auto& x : sequence) x = random() % 7;
  Field<7>::divisions = 0;
  const auto coefficients = blueberry::berlekamp_massey(sequence);
  require(Field<7>::divisions <= 151, seed, 0, "cached inverses");
  for (int i = static_cast<int>(coefficients.size()); i < 300; ++i) {
    Field<7> value = 0;
    for (int j = 0; j < static_cast<int>(coefficients.size()); ++j) value += coefficients[j] * sequence[i - j - 1];
    require(value == sequence[i], seed, i, "long recurrence");
  }
  check_kth_boundaries<atcoder::modint998244353>(seed);
  check_kth_boundaries<atcoder::static_modint<257>>(seed);
  check_kth_boundaries<atcoder::modint1000000007>(seed);
  check_kth_boundaries<atcoder::static_modint<2>>(seed);
}
