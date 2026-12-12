#pragma once

#include <algorithm>
#include <vector>

namespace blueberry {

template <class Sequence>
std::vector<int> z_algorithm(const Sequence& sequence) {
  const int n = static_cast<int>(sequence.size());
  if (n == 0) return {};
  std::vector<int> z(n);
  z[0] = n;
  for (int i = 1, matched = 0; i < n;) {
    if (matched == 0) {
      while (i < n) {
        if (sequence[matched] == sequence[i]) break;
        ++i;
      }
      if (i == n) break;
      matched = 1;
    }
    while (i + matched < n && sequence[matched] == sequence[i + matched]) ++matched;
    if (i + matched == n) {
      while (i < n) {
        const int width = std::min(i, n - i);
        for (int j = 0; j < width; ++j) z[i + j] = std::min(z[j], n - i - j);
        i += width;
      }
      break;
    }
    z[i] = matched;
    int offset = 1;
    while (--matched && z[offset] != matched) {
      z[i + offset] = std::min(z[offset], matched);
      ++offset;
    }
    i += offset;
  }
  return z;
}

}
