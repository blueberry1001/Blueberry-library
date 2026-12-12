#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>
#include "blueberry/string/lyndon-factorization.hpp"
#include "blueberry/string/prefix-function.hpp"

using namespace std;
using Clock = chrono::steady_clock;

template <class Seq>
struct Twice {
  const Seq& s;
  int n;
  int size() const { return 2 * n; }
  decltype(auto) operator[](int i) const { return s[i < n ? i : i - n]; }
};

template <class Seq>
int index_of_minimum(const Seq& s) {
#if ROTATION == 3
  return blueberry::minimum_rotation(s);
#else
  const int n = s.size();
  if (!n) return 0;
#if ROTATION == 2
  int begin = 0, answer = 0;
  while (begin < n) {
    answer = begin;
    int j = begin + 1, k = begin;
    while (j < n && !(s[j] < s[k])) {
      k = s[k] < s[j] ? begin : k + 1;
      ++j;
    }
    if (j == n) {
      while (j < 2 * n && k < n && !(s[j - n] < s[k])) {
        k = s[k] < s[j - n] ? begin : k + 1;
        ++j;
      }
      if (k == n) break;
    }
    int p = j - k;
    do begin += p; while (begin <= k);
  }
  return answer;
#else
#if ROTATION == 1
  auto b = blueberry::lyndon_factorization(Twice<Seq>{s, n});
#else
  Seq twice;
  twice.reserve(2 * n);
  twice.insert(twice.end(), s.begin(), s.end());
  twice.insert(twice.end(), s.begin(), s.end());
  auto b = blueberry::lyndon_factorization(twice);
#endif
  auto it = lower_bound(b.begin(), b.end(), n);
  return it[-1] % (*it - it[-1]);
#endif
#endif
}

template <class Seq>
void bench(mt19937& rng, int n, const string& shape) {
  vector<Seq> data(max(1, 500000 / n), Seq(n, 'a'));
  for (auto& s : data) for (int i = 0; i < n; ++i) {
    if (shape == "lower") s[i] += rng() % 26;
    if (shape == "binary") s[i] += rng() % 2;
    if (shape == "biased") s[i] += rng() % 50 == 0;
    if (shape == "periodic") s[i] = "bacabaaa"[i % 8];
    if (shape == "near") s[i] += i == n - 1;
    if (shape == "start") s[i] += i == 0;
    if (shape == "int4") s[i] = int(rng() % 4) - 2;
    if (shape == "wide") s[i] = int(rng());
  }
  uint64_t hash = 0;
  auto start = Clock::now();
  for (const auto& s : data) hash = hash * 1000003 + index_of_minimum(s);
  auto duration = Clock::now() - start;
  cout << "index," << n << ',' << shape << ',' << data.size() << ',' << hash << ','
       << chrono::duration<double, milli>(duration).count() << '\n';
}

constexpr int circle = 360000;
auto encode(const vector<int>& angles) {
#if ROTATION < 2
  auto s = angles;
  sort(s.begin(), s.end());
  const int end = s.front() + circle;
  for (int i = 1; i < int(s.size()); ++i) s[i - 1] = s[i] - s[i - 1];
  s.back() = end - s.back();
#else
  string s(circle, 0);
  for (int x : angles) s[x] = 1;
#endif
  return s;
}

bool possible(const vector<int>& a, const vector<int>& b) {
  auto s = encode(a), t = encode(b);
  const int n = s.size();
#if ROTATION % 2
  int i = blueberry::minimum_rotation(s), j = blueberry::minimum_rotation(t);
  for (int k = 0; k < n; ++k) {
    if (s[i] != t[j]) return false;
    if (++i == n) i = 0;
    if (++j == n) j = 0;
  }
  return true;
#else
  auto pi = blueberry::prefix_function(t);
  for (int i = 0, j = 0; i < 2 * n - 1; ++i) {
    auto x = s[i < n ? i : i - n];
    while (j && x != t[j]) j = pi[j - 1];
    if (x == t[j]) ++j;
    if (j == n) return true;
  }
  return false;
#endif
}

int main() {
  mt19937 rng(20261212);
  for (int n : {32, 4096, 1000000}) {
    for (string shape : {"lower", "binary", "biased", "unary", "periodic", "near", "start"})
      bench<string>(rng, n, shape);
    for (string shape : {"int4", "wide"}) bench<vector<int>>(rng, min(n, 300000), shape);
  }
  for (int n : {4096, 200000}) for (string shape : {"equal", "independent", "cluster"}) {
    vector<int> a(circle);
    iota(a.begin(), a.end(), 0);
    if (shape != "cluster") shuffle(a.begin(), a.end(), rng);
    a.resize(n);
    auto b = a;
    for (int& x : b) x = (x + 137333) % circle;
    if (shape == "independent") {
      b.resize(circle);
      iota(b.begin(), b.end(), 0);
      shuffle(b.begin(), b.end(), rng);
      b.resize(n);
    }
    shuffle(a.begin(), a.end(), rng);
    shuffle(b.begin(), b.end(), rng);
    auto start = Clock::now();
    bool answer = possible(a, b);
    auto duration = Clock::now() - start;
    cout << "clock," << n << ',' << shape << ",1," << answer << ','
         << chrono::duration<double, milli>(duration).count() << '\n';
  }
}
