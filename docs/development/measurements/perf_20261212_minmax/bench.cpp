#include "blueberry/data-structure/double-ended-priority-queue.hpp"
#include <cstdint>
#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <vector>

int main(int argc, char** argv) {
  if (argc != 5) return 1;
  std::string mode(argv[1]);
  int n = std::stoi(argv[2]), q = std::stoi(argv[3]);
  std::mt19937_64 rng(std::stoull(argv[4]));
  auto value = [&](int i) -> long long {
    if (mode == "same") return 7;
    if (mode == "ascending") return i;
    if (mode == "descending") return -i;
    if (mode == "ties") return rng() % 5;
    return static_cast<long long>(rng() % 2000000001ULL) - 1000000000;
  };
  std::vector<long long> a(n), extra(q);
  std::vector<char> actions(q);
  for (int i = 0; i < n; ++i) a[i] = value(i);
  for (int i = 0; i < q; ++i) {
    if (mode == "empty") actions[i] = (i % 2 == 0) ? 0 : 1 + rng() % 2;
    else if (mode == "push") actions[i] = 0;
    else if (mode == "drain") actions[i] = 1 + i % 2;
    else if (i % 2) actions[i] = 0;
    else if (mode == "ascending") actions[i] = 1;
    else if (mode == "descending") actions[i] = 2;
    else actions[i] = 1 + rng() % 2;
    if (!actions[i]) extra[i] = value(n + i);
  }
  std::uint64_t checksum = 0;
  auto consume = [&](long long x) {
    checksum = checksum * 1000000007 + static_cast<std::uint64_t>(x);
  };
  auto start = std::clock();
  blueberry::DoubleEndedPriorityQueue<long long> heap(a);
  auto ready = std::clock();
  for (int i = 0; i < q; ++i) {
    if (!actions[i]) heap.push(extra[i]);
    else if (actions[i] == 1) {
      consume(heap.min());
      heap.pop_min();
    } else {
      consume(heap.max());
      heap.pop_max();
    }
  }
  auto end = std::clock();
  consume(heap.size());
  if (!heap.empty()) {
    consume(heap.min());
    consume(heap.max());
  }
  std::cout << 1000.0 * (ready - start) / CLOCKS_PER_SEC << ' '
            << 1000.0 * (end - ready) / CLOCKS_PER_SEC << ' ' << checksum << '\n';
}
