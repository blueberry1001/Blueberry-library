#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#include "blueberry/graph/minimum-spanning-forest.hpp"

using namespace std;
using S = int64_t;
using U = uint64_t;
template<class T> using Edges = vector<tuple<int, int, T>>;
mt19937_64 rng;
U seed;
int tests;
size_t checked, selected;

template<class T>
void check(string tag, int n, const Edges<T>& e, bool tree = false) {
  ++tests;
  auto expected = mst_base::minimum_spanning_forest(n, e);
  auto copy = e;
  auto actual = blueberry::minimum_spanning_forest(n, copy);
  auto& ids = expected.second;
  if (tree) {
    vector<int> order;
    for (int i = 0; i < int(e.size()); ++i) if (get<0>(e[i]) != get<1>(e[i])) order.push_back(i);
    stable_sort(order.begin(), order.end(), [&](int a, int b) { return get<2>(e[a]) < get<2>(e[b]); });
    if (order != ids) { cerr << "baseline tree order failed: " << tag << '\n'; exit(1); }
  }
  if (expected != actual || copy != e) {
    cerr << "seed=" << seed << " test=" << tests << " case=" << tag << " n=" << n << " m=" << e.size()
         << " cost_match=" << (expected.first == actual.first) << " input_match=" << (copy == e) << '\n';
    const auto [a,b] = mismatch(ids.begin(), ids.end(), actual.second.begin(), actual.second.end());
    cerr << "index=" << (a - ids.begin()) << " expected=" << (a == ids.end() ? -1 : *a)
         << " actual=" << (b == actual.second.end() ? -1 : *b) << '\n';
    exit(1);
  }
  selected += ids.size();
  checked += e.size();
}

template<class T>
void buckets() {
  constexpr int sizes[]{1, 2, 31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 4095, 4096, 4097};
  constexpr int high[]{0, 1, 2, 8, 15, 16, 24, 31, 32, 38, 47, 48, 63, 64, 81, 82, 83};
  for (int mask = 0; mask < 8; ++mask) {
    Edges<T> e;
    for (int i = 0; i < 3 * 17; ++i) {
      for (int j = 0; j < sizes[(i + mask) % 17]; ++j) {
        uint32_t key = uint32_t(high[i % 17] + (i / 17) * 86) << 24;
        for (int p = 0; p < 3; ++p)
          key |= uint32_t(mask >> p & 1 ? (j ? rng() % 17 : 0) : 255) << (p * 8);
        S w = is_signed_v<T> ? S(key) - (S(1) << 31) : S(key);
        e.emplace_back(0, int(e.size()) + 1, T(w));
      }
    }
    shuffle(e.begin(), e.end(), rng);
    int n = int(e.size()) + 1 + mask % 2;
    check("bucket-sparse-" + to_string(mask), n, e, true);
    while (int(e.size()) < 2 * n) {
      S fill = (S(132 + e.size() % 16) << 24) - (is_signed_v<T> ? (S(1) << 31) : 0);
      e.emplace_back(0, 0, T(fill));
    }
    check("bucket-dense-" + to_string(mask), n, e, true);
  }
  for (int m : {32767, 32768, 32769, 65536}) for (int div : {4, 16}) for (int delta : {-1, 0, 1}) {
    int width = m / div + delta;
    Edges<T> e;
    for (int i = 0; i < m; ++i) {
      int group = i < width ? 0 : 1 + (i - width) % div;
      uint32_t key = (uint32_t(255 * group / div) << 24) | (rng() % 4097);
      S w = is_signed_v<T> ? S(key) - (S(1) << 31) : S(key);
      e.emplace_back(i, i + 1, T(w));
    }
    shuffle(e.begin(), e.end(), rng);
    check("sparse-width-" + to_string(width), m + 1, e, true);
    if (m == 32768 && !delta) {
      check("sparse-isolate", m + 2, e, true);
      for (auto& [u, v, w] : e) if (v == m) v = u;
      check("sparse-loop", m, e, true);
    }
  }
}

template<class T>
void extremes(string tag, T low, T high) {
  for (int pos : {0, 4096, 8192}) {
    Edges<T> e(8193, {2, 2, T{}});
    for (int i = 1; i < 8192; i += 5) e[i] = {0, 1, high};
    e[pos] = {1, 0, low};
    check(tag + "-min", 5000, e);
    e[pos] = {0, 0, low};
    check(tag + "-max", 3, e);
  }
}

struct Weight {
  S value = 0;
  Weight& operator+=(Weight w) { value += w.value; return *this; }
  friend bool operator<(Weight a, Weight b) { return a.value < b.value; }
  friend bool operator==(Weight, Weight) = default;
};

int main(int argc, char** argv) {
  seed = argc > 1 ? strtoull(argv[1], nullptr, 0) : 20261212;
  rng.seed(seed);
  check<S>("empty-large", 100000, {});
  buckets<S>(); buckets<U>();
  for (int m : {8191, 8192, 8193, 65537}) for (int n : {19, 1024, 1025, 4096, 4097, 12289}) {
    for (int mode = 0; mode < 6; ++mode) {
      Edges<S> e;
      for (int i = 0; i < m; ++i) {
        int u = rng() % n, v = rng() % n;
        S w = S(int32_t(rng()));
        if (mode < 2) w = (i % 2 ? 4095 + mode : 0) - 2048;
        if (mode == 2) { u /= 2; v /= 2; w = S(rng() % 32) - 16; }
        if (mode == 3) w = S(m - i) * 271;
        if (mode == 4) { u = i % 5; v = (i + 1) % 5; w = S(i % 256) * 16777216 - 2147483648LL; }
        if (mode == 5 && i < n - 1) { u = i; v = i + 1; w = INT32_MIN; }
        e.emplace_back(u, v, w);
      }
      if (mode == 2) { e.front() = {0, 0, INT32_MIN}; e.back() = {0, n - 1, INT32_MAX}; }
      check("shape-" + to_string(mode), n, e);
    }
  }
  for (int pos : {0, 4096, 8192}) {
    Edges<S> e(8193, {0, 1, -7});
    Edges<U> f(8193, {0, 1, 7});
    for (S w : {S(INT32_MIN) - 1, S(INT32_MAX) + 1}) {
      e[pos] = {1, 2, w}; check("outside-i32", 3, e);
    }
    f[pos] = {1, 2, U(UINT32_MAX) + 1}; check("outside-u32", 3, f);
  }
  extremes<int8_t>("i8", INT8_MIN, INT8_MAX);
  extremes<uint8_t>("u8", 0, UINT8_MAX);
  extremes<int16_t>("i16", INT16_MIN, INT16_MAX);
  extremes<uint16_t>("u16", 0, UINT16_MAX);
  extremes<int32_t>("i32", INT32_MIN, INT32_MAX);
  extremes<uint32_t>("u32", 0, UINT32_MAX);
  extremes<S>("i64", INT64_MIN, INT64_MAX);
  extremes<U>("u64", 0, UINT64_MAX);
#ifdef __SIZEOF_INT128__
  extremes<__int128_t>("i128", -(__int128_t(1) << 100), __int128_t(1) << 100);
  extremes<__uint128_t>("u128", 0, __uint128_t(1) << 100);
#endif
  extremes<double>("double", -1.25, 3.75);
  extremes<bool>("bool", false, true);
  extremes<Weight>("custom", {-10}, {8});
  cout << "PASS seed=" << seed << " cases=" << tests << " edges=" << checked << " ids=" << selected << '\n';
}
