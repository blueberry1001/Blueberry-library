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

template <class Text, class Pattern>
std::vector<int> z_match(const Text& text, const Pattern& pattern) {
  const int n = static_cast<int>(text.size()), m = std::min(n, static_cast<int>(pattern.size()));
  std::vector<int> lengths(n);
  if (m == 0) return lengths;
  if (m == 1) {
    for (int i = 0; i < n; ++i) lengths[i] = pattern[m - 1] == text[i] ? 1 : 0;
    return lengths;
  }
  struct Prefix {
    const Pattern& p;
    int n;
    int size() const { return n; }
    decltype(auto) operator[](int i) const { return p[i]; }
  };
  std::vector<int> z;
  for (int i = 0, matched = 0; i < n;) {
    if (matched == 0) {
      while (i < n) {
        if (pattern[matched] == text[i]) break;
        ++i;
      }
      if (i == n) break;
      matched = 1;
    }
    while (matched < m && i + matched < n && pattern[matched] == text[i + matched]) ++matched;
    if (matched > 1 && matched > static_cast<int>(z.size())) {
      z = blueberry::z_algorithm(Prefix{pattern, matched + std::min(matched, m - matched)});
      if (matched == n) return z;
    }
    if (matched == m && m < n && z[1] == m - 1)
      while (i + m < n && pattern[m - 1] == text[i + m]) lengths[i++] = m;
    lengths[i] = matched;
    int offset = 1;
    while (--matched && z[offset] != matched) {
      lengths[i + offset] = std::min(z[offset], matched);
      ++offset;
    }
    i += offset;
  }
  return lengths;
}

}
