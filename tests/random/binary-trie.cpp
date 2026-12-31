#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <random>
#include <utility>
#include <vector>
#include "blueberry/data-structure/binary-trie.hpp"

using namespace std;

template <class UInt, int Bits>
static void fuzz_trie(uint64_t seed, int ops, bool full_range) {
  mt19937_64 rng(seed);
  const UInt mask = Bits == numeric_limits<UInt>::digits
                        ? numeric_limits<UInt>::max()
                        : static_cast<UInt>((UInt{1} << Bits) - 1);
  auto gen = [&]() -> UInt {
    if (!full_range && (rng() % 5 == 0)) {
      return static_cast<UInt>((rng() % 16) & mask);
    }
    if (rng() % 17 == 0) return 0;
    if (rng() % 17 == 0) return mask;
    if (rng() % 17 == 0) return static_cast<UInt>(UInt{1} << (Bits - 1));
    return static_cast<UInt>(static_cast<UInt>(rng()) & mask);
  };
  blueberry::BinaryTrie<UInt, Bits> trie;
  vector<UInt> oracle;
  for (int i = 0; i < ops; ++i) {
    const int op = static_cast<int>(rng() % 10);
    const UInt x = gen();
    if (op < 4) {
      trie.insert(x);
      oracle.push_back(x);
    } else if (op < 6) {
      const UInt y = (!oracle.empty() && rng() % 2) ? oracle[rng() % oracle.size()] : x;
      auto it = find(oracle.begin(), oracle.end(), y);
      const bool expected = it != oracle.end();
      if (expected) oracle.erase(it);
      assert(trie.erase(y) == expected);
    } else if (op == 6) {
      const int expected = static_cast<int>(count(oracle.begin(), oracle.end(), x));
      assert(trie.count(x) == expected);
    } else if (op == 7) {
      int expected = 0;
      for (UInt v : oracle) expected += v < x;
      assert(trie.rank(x) == expected);
    } else if (op == 8) {
      sort(oracle.begin(), oracle.end());
      const int k = static_cast<int>(rng() % (oracle.size() + 3)) - 1;
      auto actual = trie.kth(k);
      if (k < 0 || k >= static_cast<int>(oracle.size())) assert(!actual);
      else assert(actual.value() == oracle[k]);
    } else {
      auto actual = trie.xor_min(x);
      if (oracle.empty()) assert(!actual);
      else {
        UInt best = numeric_limits<UInt>::max();
        for (UInt v : oracle) best = min(best, static_cast<UInt>(v ^ x));
        assert(actual.value() == best);
      }
    }
    assert(trie.size() == static_cast<int>(oracle.size()));
    assert(trie.empty() == oracle.empty());
  }
  auto copy = trie;
  copy.insert(0);
  assert(copy.size() == trie.size() + 1);
  auto moved = std::move(copy);
  assert(copy.empty() && copy.size() == 0);
  copy.insert(mask);
  assert(copy.count(mask) == 1);
  auto* self = &moved;
  moved = std::move(*self);
  sort(oracle.begin(), oracle.end());
  for (UInt v : oracle) assert(trie.erase(v));
  assert(trie.empty() && !trie.xor_min(0) && !trie.kth(0));
  trie.insert(mask);
  trie.clear();
  assert(trie.empty() && trie.rank(mask) == 0);
  trie.insert(0);
  assert(trie.count(0) == 1);
}

int main(int argc, char** argv) {
  const uint64_t seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 1;
  fuzz_trie<uint8_t, 1>(seed + 1, 200, true);
  fuzz_trie<uint8_t, 2>(seed + 2, 200, true);
  fuzz_trie<uint8_t, 3>(seed + 3, 250, true);
  fuzz_trie<uint8_t, 4>(seed + 4, 250, true);
  fuzz_trie<uint8_t, 5>(seed + 5, 250, true);
  fuzz_trie<uint8_t, 7>(seed + 6, 300, true);
  fuzz_trie<uint8_t, 8>(seed + 7, 300, true);
  fuzz_trie<uint16_t, 15>(seed + 8, 350, false);
  fuzz_trie<uint16_t, 16>(seed + 9, 350, false);
  fuzz_trie<uint32_t, 30>(seed + 10, 400, false);
  fuzz_trie<uint32_t, 32>(seed + 11, 400, false);
  fuzz_trie<uint64_t, 63>(seed + 12, 400, false);
  fuzz_trie<uint64_t, 64>(seed + 13, 400, false);
  fuzz_trie<uint64_t, 64>(seed + 14, 400, true);
}
