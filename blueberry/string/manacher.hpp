#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <vector>

namespace blueberry {

template <class Sequence>
std::vector<int> manacher(const Sequence& sequence) {
  assert(sequence.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max() / 2));
  const int n = static_cast<int>(sequence.size());
  if (n == 0) return {};
  std::vector<int> length(2 * n - 1);
  for (int parity = 0; parity < 2; ++parity) {
    int center = 0, right = 0;
    for (int i = 0; i < n - parity; ++i) {
      int r = i + 1;
      if (r < right) {
        const int mirror = length[2 * (2 * center - i) + parity];
        const int cap = 2 * (right - r) + 1 - parity;
        if (mirror != cap) {
          length[2 * i + parity] = std::min(mirror, cap);
          continue;
        }
        r = right;
      }
      int l = 2 * i + 1 + parity - r;
      while (l > 0 && r < n && sequence[l - 1] == sequence[r]) { --l; ++r; }
      length[2 * i + parity] = r - l;
      center = i;
      right = r;
    }
  }
  return length;
}

}
