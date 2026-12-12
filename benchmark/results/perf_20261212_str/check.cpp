#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>
#include "blueberry/string/aho-corasick.hpp"
#include "blueberry/string/prefix-function.hpp"

struct Pattern {
  std::size_t size() const { return 2; }
  int operator[](std::size_t i) const { return static_cast<int>(i); }
  int operator[](const char*) const = delete;
};

int main(int argc, char** argv) {
  assert((blueberry::kmp_search(std::vector<int>{2, 2, 0, 1}, Pattern{}) == std::vector<int>{2}));
  std::mt19937 rng(argc > 1 ? std::strtoul(argv[1], nullptr, 10) : 20261212);
  for (int n = 0; n <= 60; ++n) {
    std::vector<int> text(n);
    for (int& x : text) x = rng() % 3;
    for (int m = 0; m <= n; ++m) {
      std::vector<short> pattern(text.end() - m, text.end());
      std::vector<int> expected;
      for (int i = 0; i + m <= n; ++i) {
        int j = 0;
        while (j < m && text[i + j] == pattern[j]) ++j;
        if (j == m) expected.push_back(i);
      }
      assert(blueberry::kmp_search(text, pattern) == expected);
    }
  }
  blueberry::AhoCorasick<256, 0> ac(2);
  const std::string path("a\0\xff", 3);
  const int id = ac.add(path);
  assert(id == 3 && ac.parent(id) == 2 && ac.add(path) == id);
  auto copy = ac;
  const int suffix = ac.add(path.substr(1));
  for (int i = 0; i < 256; ++i) ac.add(std::string("a") + static_cast<char>(i));
  copy.build();
  ac.build();
  ac.build();
  assert(copy.link(id) == 0 && ac.link(id) == suffix);
  assert(ac.next(2, path.back()) == id && ac.next(id, 'a') == 1);
  const auto hits = ac.count(path + path.substr(1) + path);
  assert(hits[id] == 2 && hits[suffix] == 3 && hits[0] == 9);
}
