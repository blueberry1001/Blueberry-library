#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <random>
#include <string>
#include <vector>
#include <atcoder/modint>
#include "blueberry/string/count-subsequences.hpp"
#include "blueberry/string/z-algorithm.hpp"

struct Sequence {
  const std::string& s;
  int size() const { return static_cast<int>(s.size()); }
  char operator[](int i) const {
    assert(0 <= i && i < size());
    return s[i];
  }
  char operator[](const char*) const = delete;
};

void check_z(const std::string& s) {
  const int n = static_cast<int>(s.size());
  std::vector<int> expected(n);
  for (int i = 0; i < n; ++i)
    while (i + expected[i] < n && s[expected[i]] == s[i + expected[i]]) ++expected[i];
  assert(blueberry::z_algorithm(Sequence{s}) == expected);
}

template <class T>
void check_count() {
  using Mint = atcoder::modint998244353;
  for (int n : {255, 256, 257, 4096, 65535, 65536, 65537, 131072}) {
    for (int diff : {n - 2, n - 1, n, n + 1, 2 * n - 2, 2 * n - 1, 2 * n, 2 * n + 1}) {
      for (T low : {std::numeric_limits<T>::min(), T(std::numeric_limits<T>::max() - diff)}) {
        std::vector<T> a(n, low);
        a[n - 2] = low + diff;
        assert(blueberry::count_subsequences<Mint>(a).val() == 3 * n - 3);
      }
    }
  }
}

int main() {
  for (int sigma : {2, 3}) {
    int words = 1;
    for (int n = 0; n <= (sigma == 2 ? 18 : 11); ++n) {
      std::string s(n, 0);
      for (int code = 0; code < words; ++code) {
        int x = code;
        for (char& c : s) {
          c = static_cast<char>(x % sigma);
          x /= sigma;
        }
        check_z(s);
      }
      words *= sigma;
    }
  }
  std::mt19937 rng(20261212);
  for (int p : {1, 2, 3, 7, 11, 32, 127}) {
    std::string block(p, 0);
    for (char& c : block) c = static_cast<char>(rng());
    for (int i = p; i <= 4096; i *= 2) {
      for (int n : {i - 1, i, i + 1}) {
        std::string s(n, 0);
        for (int j = 0; j < n; ++j) s[j] = block[j % p];
        check_z(s);
        if (n) s.back() ^= 1;
        check_z(s);
      }
    }
  }
  check_count<std::int32_t>();
  check_count<std::uint32_t>();
  check_count<std::int64_t>();
  check_count<std::uint64_t>();
}
