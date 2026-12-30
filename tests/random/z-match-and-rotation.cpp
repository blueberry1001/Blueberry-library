#include "blueberry/string/lyndon-factorization.hpp"
#include "blueberry/string/z-algorithm.hpp"

#include <cstdlib>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

template <class Text, class Pattern>
std::vector<int> brute_z_match(const Text& text, const Pattern& pattern) {
  std::vector<int> res(text.size(), 0);
  for (std::size_t i = 0; i < text.size(); ++i) {
    std::size_t k = 0;
    while (i + k < text.size() && k < pattern.size() && text[i + k] == pattern[k]) ++k;
    res[i] = static_cast<int>(k);
  }
  return res;
}

template <class Sequence, class Compare = std::less<>>
int brute_min_rotation(const Sequence& seq, Compare comp = {}) {
  const std::size_t n = seq.size();
  if (n == 0) return 0;
  std::size_t best = 0;
  for (std::size_t i = 1; i < n; ++i) {
    for (std::size_t k = 0; k < n; ++k) {
      const auto& a = seq[(i + k) % n];
      const auto& b = seq[(best + k) % n];
      if (comp(a, b)) {
        best = i;
        break;
      }
      if (comp(b, a)) break;
    }
  }
  return static_cast<int>(best);
}

void check(bool ok, unsigned long long seed, const char* msg) {
  if (!ok) {
    std::cerr << "FAIL seed=" << seed << ": " << msg << "\n";
    std::exit(1);
  }
}

void test_fixed(unsigned long long seed) {
  for (const char* t_raw : {"", "a", "aa", "aaaa", "ababab", "abacaba"}) {
    const std::string t(t_raw);
    for (const char* p_raw : {"", "a", "b", "aa", "ab", "aba", "abababx", "aaaaaaaa"}) {
      const std::string p(p_raw);
      check(blueberry::z_match(t, p) == brute_z_match(t, p), seed, "fixed z_match string");
    }
  }
  for (const char* s_raw : {"", "a", "aa", "aaa", "ab", "ba", "aba", "bab", "abab", "baba", "bcabca", "aaabaaab"}) {
    const std::string s(s_raw);
    check(blueberry::minimum_rotation(s) == brute_min_rotation(s), seed, "fixed min_rotation string");
    check(blueberry::minimum_rotation(s, std::greater<>{}) == brute_min_rotation(s, std::greater<>{}),
          seed, "fixed min_rotation greater");
  }
  check(blueberry::z_match(std::vector<int>{}, std::vector<int>{1, 2}).empty(), seed, "empty vector z_match");
  check(blueberry::minimum_rotation(std::vector<int>{3, 1, 2, 1, 2}) == 1, seed, "vector min_rotation tie");
}

}

int main(int argc, char** argv) {
  const char* env_seed = std::getenv("BLUEBERRY_RANDOM_SEED");
  const unsigned long long seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10)
                                : env_seed ? std::strtoull(env_seed, nullptr, 10) : 1ULL;
  std::mt19937_64 rng(seed);
  test_fixed(seed);
  for (int trial = 0; trial < 200; ++trial) {
    const int alpha = static_cast<int>(rng() % 5) + 1;
    const int n = static_cast<int>(rng() % 40);
    const int m = static_cast<int>(rng() % 40);
    std::string t(n, 'a'), p(m, 'a');
    for (char& c : t) c = static_cast<char>('a' + rng() % alpha);
    for (char& c : p) c = static_cast<char>('a' + rng() % alpha);
    check(blueberry::z_match(t, p) == brute_z_match(t, p), seed, "random z_match string");
    check(blueberry::minimum_rotation(t) == brute_min_rotation(t), seed, "random min_rotation string");
    check(blueberry::minimum_rotation(t, std::greater<>{}) == brute_min_rotation(t, std::greater<>{}),
          seed, "random min_rotation string greater");
    std::vector<int> vt(n), vp(m);
    for (int& x : vt) x = static_cast<int>(rng() % alpha) - 1;
    for (int& x : vp) x = static_cast<int>(rng() % alpha) - 1;
    check(blueberry::z_match(vt, vp) == brute_z_match(vt, vp), seed, "random z_match vector");
    check(blueberry::minimum_rotation(vt) == brute_min_rotation(vt), seed, "random min_rotation vector");
    check(blueberry::minimum_rotation(vt, std::greater<>{}) == brute_min_rotation(vt, std::greater<>{}),
          seed, "random min_rotation vector greater");
  }
  return 0;
}
