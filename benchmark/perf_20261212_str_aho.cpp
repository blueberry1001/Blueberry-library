#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "blueberry/string/aho-corasick.hpp"

template<int Alphabet = 26>
void measure(std::string shape, int words, int length, int text_size, int repeat, bool reserve = false) {
  constexpr int first = Alphabet == 256 ? 0 : 'a';
  std::mt19937 rng(1729);
  auto make = [&](int n) {
    std::string s(n, first);
    for (char& c : s) {
      if (shape == "repeated" || (shape == "biased" && rng() % 10)) continue;
      c = static_cast<char>(first + rng() % Alphabet);
    }
    return s;
  };
  const auto text = make(text_size);
  std::vector<std::string> patterns;
  for (int i = 0; i < words; ++i) patterns.push_back(make(length));

  using clock = std::chrono::steady_clock;
  std::chrono::duration<double, std::milli> add{}, build{}, count{};
  std::uint64_t checksum = 0;
  int nodes = 0;
  for (int trial = 0; trial < repeat; ++trial) {
    auto t0 = clock::now();
    blueberry::AhoCorasick<Alphabet, first> ac(reserve ? words * length + 1 : 0);
    for (const auto& s : patterns) checksum += ac.add(s);
    auto t1 = clock::now();
    ac.build();
    auto t2 = clock::now();
    auto result = ac.count(text);
    auto t3 = clock::now();
    add += t1 - t0;
    build += t2 - t1;
    count += t3 - t2;
    nodes = ac.size();
    for (int i = 0; i < nodes; ++i)
      checksum = checksum * 1000003 + result[i] + ac.link(i) * 31ULL + ac.parent(i);
  }
  auto report = [&](const char* op, auto elapsed) {
    std::cout << op << ',' << nodes << ',' << shape << '-' << Alphabet << '-' << words << '-'
              << length << '-' << reserve << ',' << repeat << ',' << checksum << ',' << elapsed.count() << '\n';
  };
  report("add", add);
  report("build", build);
  report("count", count);
  report("total", add + build + count);
}

int main() {
  measure("random", 6, 8, 120, 1800);
  measure("random", 500, 24, 20000, 10);
  measure("random", 12000, 32, 200000, 1);
  measure("random", 12000, 32, 200000, 1, true);
  measure("biased", 12000, 32, 200000, 1);
  measure("repeated", 1, 100000, 200000, 1);
  measure("repeated", 1, 100000, 200000, 1, true);
  measure("random", 100000, 4, 200000, 1);
  measure<2>("random", 12000, 32, 200000, 1);
  measure<256>("random", 500, 32, 200000, 1);
}
