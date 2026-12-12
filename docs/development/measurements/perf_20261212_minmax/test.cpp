#include "blueberry/data-structure/double-ended-priority-queue.hpp"
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include <utility>
#include <vector>
using namespace std;

struct Item {
  int key, id;
  Item(int k, int i) : key(k), id(i) {}
};
struct Order {
  bool reverse;
  explicit Order(bool r) : reverse(r) {}
  bool operator()(const Item& a, const Item& b) const {
    return reverse ? a.key > b.key : a.key < b.key;
  }
};

int main(int argc, char** argv) {
  const auto seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 1;
  mt19937_64 rng(seed);
  using Heap = blueberry::DoubleEndedPriorityQueue<Item, Order>;
  using Bag = multiset<pair<int, int>>;
  vector<int> sizes;
  for (int i = 0; i <= 131; ++i) sizes.push_back(i);
  for (int i = 1020; i <= 1027; ++i) sizes.push_back(i);
  for (int n : sizes) for (bool rev : {false, true}) for (int kind = 0; kind < 5; ++kind) {
    auto check = [&](bool ok, const char* op, size_t left) {
      if (ok) return;
      cerr << "seed=" << seed << " n=" << n << " reverse=" << rev << " kind=" << kind
           << " op=" << op << " left=" << left << '\n';
      exit(1);
    };
    vector<Item> input;
    Bag ref;
    for (int i = 0; i < n; ++i) {
      int key[] = {0, i, -i, int(rng() % 4), int(rng() % 100000)};
      input.emplace_back(key[kind], i);
      ref.emplace(key[kind], i);
    }
    auto drain = [&](Heap& q, Bag bag, int mode) {
      while (!bag.empty()) {
        check(!q.empty() && q.size() == bag.size(), "size", bag.size());
        int lo = bag.begin()->first, hi = bag.rbegin()->first;
        check(q.min().key == (rev ? hi : lo) && q.max().key == (rev ? lo : hi), "ends", bag.size());
        bool low = mode == 0 || (mode == 2 && bag.size() % 2) || (mode == 3 && rng() % 2);
        Item x = low ? q.min() : q.max();
        auto it = bag.find({x.key, x.id});
        check(it != bag.end(), "identity", bag.size());
        bag.erase(it);
        if (low) q.pop_min(); else q.pop_max();
      }
      check(q.empty() && q.size() == 0, "drained", 0);
    };
    Heap base(input, Order(rev));
    Heap copy(base), assigned(vector<Item>{{-1, -1}}, Order(!rev));
    check(&(assigned = base) == &assigned, "copy assignment", n);
    Heap moved(std::move(copy));
    check(copy.empty(), "move ctor", n);
    Heap target(vector<Item>{{-1, -1}}, Order(!rev));
    check(&(target = std::move(assigned)) == &target && assigned.empty(), "move assignment", n);
    auto& self = target;
    target = std::move(self);
    drain(moved, ref, 0);
    drain(target, ref, 1);
    drain(base, ref, 2);
    for (const auto& x : input) copy.push(x);
    if (n) {
      ref.emplace(copy.min().key, copy.min().id);
      copy.push(copy.min());
      copy.reserve(n + 2);
      ref.emplace(copy.max().key, copy.max().id);
      copy.push(copy.max());
    }
    drain(copy, ref, 3);
  }
}
