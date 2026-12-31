#pragma once

#include <cassert>
#include <cstddef>
#include <limits>
#include <vector>

namespace blueberry {

template <class Sequence>
std::vector<int> prefix_function(const Sequence& sequence) {
  assert(sequence.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
  const int n = static_cast<int>(sequence.size());
  std::vector<int> prefix(n);
  for (int i = 1, j = 0; i < n; ++i) {
    if (sequence[i] == sequence[j]) ++j;
    else while (j > 0) {
      j = prefix[j - 1];
      if (sequence[i] == sequence[j]) { ++j; break; }
    }
    prefix[i] = j;
  }
  return prefix;
}

template <class Text, class Pattern>
std::vector<int> kmp_search(const Text& text, const Pattern& pattern) {
  assert(text.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
  assert(pattern.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
  const int n = static_cast<int>(text.size()), m = static_cast<int>(pattern.size());
  std::vector<int> result;
  if (m > n) return {};
  if (m == 0) {
    result.resize(static_cast<std::size_t>(n) + 1);
    for (std::size_t i = 0; i < result.size(); ++i) result[i] = static_cast<int>(i);
    return result;
  }
  int start = 0, j = 0;
  while (start < n - m && !(text[start] == pattern[j])) ++start;
  if (start == n - m) {
    for (int i = 0; i < m; ++i) if (!(text[start + i] == pattern[i])) return {};
    return {start};
  }
  const auto prefix = prefix_function(pattern);
  for (int i = start; i < n; ++i) {
    while (j > 0 && !(text[i] == pattern[j])) j = prefix[j - 1];
    if (text[i] == pattern[j]) ++j;
    if (j == m) {
      result.push_back(i - m + 1);
      j = prefix[j - 1];
    }
  }
  return result;
}

}
