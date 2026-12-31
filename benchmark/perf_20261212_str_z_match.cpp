#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>
#include <atcoder/string>
#include "blueberry/string/z-algorithm.hpp"

using namespace std;
using Clock = chrono::steady_clock;

template <class Seq>
vector<int> match(const Seq& text, const Seq& pattern, int& offset) {
#ifdef Z_MATCH
  offset = 0;
  return blueberry::z_match(text, pattern);
#else
  offset = min(text.size(), pattern.size());
  Seq s;
  s.reserve(offset + text.size());
  s.insert(s.end(), pattern.begin(), pattern.begin() + offset);
  s.insert(s.end(), text.begin(), text.end());
#ifdef Z_ACL
  return atcoder::z_algorithm(s);
#else
  return blueberry::z_algorithm(s);
#endif
#endif
}

template <class Seq>
void measure(mt19937& rng, int n, int m, const string& shape, bool solve = false) {
  auto generate = [&](int size) {
    Seq s(size, 'a');
    for (int i = 0; i < size; ++i) {
      if (shape == "lower" || shape == "pieces") s[i] += rng() % 26;
      if (shape == "binary") s[i] += rng() % 2;
      if (shape == "biased") s[i] += rng() % 20 == 0;
      if (shape == "periodic") s[i] = "abacaba"[i % 7];
      if (shape == "int4") s[i] = int(rng() % 4) - 2;
      if (shape == "wide") s[i] = static_cast<int>(rng());
    }
    return s;
  };
  vector<pair<Seq, Seq>> cases;
  for (int k = max(1, 500000 / n); k; --k) {
    auto text = generate(n), pattern = generate(m);
    if (shape == "near") pattern.back() = 'b';
    if (shape == "absent") pattern[0] = 'b';
    if (shape == "rising") for (int i = 1; i < n; i *= 2) text[i] = 'b';
    if (shape == "pieces") for (int i = 0; i < n;) {
      int len = min<int>(1 + rng() % min(m, 256), n - i);
      copy_n(pattern.begin(), len, text.begin() + i);
      i += len;
    }
    cases.emplace_back(std::move(text), std::move(pattern));
  }
  Clock::duration elapsed{};
  uint64_t hash = 0;
  for (const auto& [text, pattern] : cases) {
    auto start = Clock::now();
    int offset;
    auto z = match(text, pattern, offset);
    if (solve) {
      int steps = 0, i = 0, end = 0;
      while (end < n) {
        int prev = end;
        for (; i <= prev; ++i) end = max(end, i + min(m, z[offset + i]));
        if (end == prev) { steps = -1; break; }
        ++steps;
      }
      elapsed += Clock::now() - start;
      hash = hash * 1000003 + steps;
    } else {
      if (offset) {
        for (int i = 0; i < n; ++i) z[i] = min(m, z[offset + i]);
        z.resize(n);
      }
      elapsed += Clock::now() - start;
      for (int x : z) hash = hash * 1000003 + x;
    }
  }
  cout << (solve ? "abc257g" : "lcp") << ',' << n << ',' << shape << '-' << m << ','
       << cases.size() << ',' << hash << ',' << chrono::duration<double, milli>(elapsed).count() << '\n';
}

int main() {
  mt19937 rng(20261212);
  for (auto [n, m] : {pair{32, 16}, {4096, 4096}, {500000, 128}, {500000, 500000}}) {
    for (string shape : {"lower", "binary", "biased", "unary", "near", "periodic", "absent", "rising", "pieces"})
      measure<string>(rng, n, m, shape);
    for (string shape : {"int4", "wide"}) measure<vector<int>>(rng, n, m, shape);
  }
  for (string shape : {"lower", "binary", "unary"}) {
    measure<string>(rng, 500000, 1, shape);
    measure<string>(rng, 4096, 65536, shape);
  }
  for (int m : {128, 500000})
    for (string shape : {"pieces", "periodic", "near", "binary", "unary"}) measure<string>(rng, 500000, m, shape, true);
}
