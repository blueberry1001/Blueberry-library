#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace blueberry {

class PrimeSieve {
 public:
  explicit PrimeSieve(int limit) : limit_(limit) {
    static constexpr auto pattern = [] {
      std::array<std::uint64_t, 3 * 5 * 7> words{};
      for (unsigned i = 1; i < words.size() * 64; i += 2)
        if (i % 3 && i % 5 && i % 7) words[i / 64] |= std::uint64_t{1} << (i % 64);
      return words;
    }();
    const unsigned n = static_cast<unsigned>(limit) + 1;
    bits_.resize(static_cast<unsigned>(limit) / 64 + 1);
    for (std::size_t i = 0; i < bits_.size(); ++i) bits_[i] = pattern[i % pattern.size()];
    bits_[0] &= ~std::uint64_t{2};
    for (unsigned p : {2, 3, 5, 7}) bits_[0] |= std::uint64_t{1} << p;
    bits_.back() &= ~std::uint64_t{0} >> (63 - limit % 64);
    constexpr unsigned block = 1 << 20;
    for (unsigned first = 0; first < n; first += block) {
      const unsigned last = std::min(n, first + block);
      for (unsigned p = 11; p * p < last; p += 2) {
        if (!is_prime(p)) continue;
        const unsigned step = 6 * p;
        for (unsigned factor : {p, p + (p % 3 == 1 ? 4u : 2u)}) {
          unsigned q = p * factor;
          if (q < first) q += (first - q + step - 1) / step * step;
          for (; q < last; q += step) bits_[q / 64] &= ~(std::uint64_t{1} << (q % 64));
        }
      }
    }
    int count = 0;
    prefix_.reserve((bits_.size() + 7) / 8);
    for (std::size_t i = 0; i < bits_.size(); ++i) {
      if (i % 8 == 0) prefix_.push_back(count);
      count += std::popcount(bits_[i]);
    }
    primes_.reserve(count);
    for (std::size_t i = 0; i < bits_.size(); ++i)
      for (auto word = bits_[i]; word; word &= word - 1)
        primes_.push_back(static_cast<int>(i * 64 + std::countr_zero(word)));
  }

  bool is_prime(int value) const {
    assert(0 <= value && value <= limit_);
    const unsigned x = value;
    return (bits_[x / 64] >> (x % 64)) & 1;
  }

  int prime_count(int value) const {
    const unsigned x = value, i = x / 64;
    int count = prefix_[i / 8];
    for (unsigned j = i / 8 * 8; j < i; ++j) count += std::popcount(bits_[j]);
    return count + std::popcount(bits_[i] & (~std::uint64_t{0} >> (63 - x % 64)));
  }

  const std::vector<int>& primes() const { return primes_; }
  int limit() const { return limit_; }

 private:
  int limit_;
  std::vector<std::uint64_t> bits_;
  std::vector<int> prefix_, primes_;
};

}
