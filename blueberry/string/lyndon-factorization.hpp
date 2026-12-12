#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <functional>
#include <limits>
#include <vector>

namespace blueberry {

template <class Sequence>
std::vector<int> lyndon_factorization(const Sequence& sequence) {
  assert(sequence.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
  const int n = static_cast<int>(sequence.size());
  std::vector<int> boundaries{0};
  int begin = 0;
  while (begin < n) {
    int scan = begin + 1, matched = begin;
    while (scan < n && !(sequence[scan] < sequence[matched])) {
      matched = sequence[matched] < sequence[scan] ? begin : matched + 1;
      ++scan;
    }
    const int period = scan - matched;
    while (begin <= matched) {
      begin += period;
      boundaries.push_back(begin);
    }
  }
  return boundaries;
}

template <class Sequence, class Compare = std::less<>>
int minimum_rotation(const Sequence& sequence, Compare comp = {}) {
  const unsigned n = static_cast<unsigned>(sequence.size());
  unsigned i = 0, j = 1, k = 0;
  auto step = [&](unsigned x, unsigned y) {
    if (comp(sequence[x], sequence[y])) j += k + 1;
    else if (comp(sequence[y], sequence[x])) {
      const unsigned next = std::max(i + k + 1, j + 1);
      i = j;
      j = next;
    } else {
      ++k;
      return;
    }
    k = 0;
  };
  while (j + k < n) step(i + k, j + k);
  while (j < n && k < n) step(i + k < n ? i + k : i + k - n, j + k < n ? j + k : j + k - n);
  return static_cast<int>(i);
}

}
