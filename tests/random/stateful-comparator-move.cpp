#include "blueberry/data-structure/double-ended-priority-queue.hpp"
#include "blueberry/data-structure/ordered-multiset.hpp"
#include "blueberry/data-structure/ordered-set.hpp"
#include "blueberry/data-structure/skew-heap.hpp"

#include <cstdlib>
#include <iostream>
#include <memory>
#include <type_traits>
#include <utility>

namespace {

int add_op(int a, int b) { return a + b; }
int zero_e() { return 0; }

struct SharedCmp {
  std::shared_ptr<int> dir;
  explicit SharedCmp(int d = 1) : dir(std::make_shared<int>(d)) {}
  bool operator()(int a, int b) const { return *dir > 0 ? a < b : a > b; }
};

void check(bool ok, const char* msg) {
  if (!ok) {
    std::cerr << "FAIL: " << msg << '\n';
    std::exit(1);
  }
}

}

int main() {
  static_assert(std::is_nothrow_move_constructible_v<blueberry::OrderedSet<int>>);
  static_assert(std::is_nothrow_move_assignable_v<blueberry::OrderedSet<int>>);
  static_assert(std::is_nothrow_move_constructible_v<blueberry::OrderedMultiset<int, add_op, zero_e>>);
  static_assert(std::is_nothrow_move_assignable_v<blueberry::OrderedMultiset<int, add_op, zero_e>>);
  static_assert(std::is_nothrow_move_constructible_v<blueberry::SkewHeap<int>>);
  static_assert(std::is_nothrow_move_assignable_v<blueberry::SkewHeap<int>>);
  static_assert(std::is_nothrow_move_constructible_v<blueberry::DoubleEndedPriorityQueue<int>>);
  static_assert(std::is_nothrow_move_assignable_v<blueberry::DoubleEndedPriorityQueue<int>>);

  {
    blueberry::OrderedSet<int, SharedCmp> a(SharedCmp(-1));
    a.insert(1); a.insert(5); a.insert(3);
    blueberry::OrderedSet<int, SharedCmp> b(std::move(a));
    a.insert(2); a.insert(10);
    check(a.kth(0) == 10 && a.kth(1) == 2, "OrderedSet moved-from ctor reuse");
    check(b.kth(0) == 5 && b.kth(2) == 1, "OrderedSet move ctor target");
    blueberry::OrderedSet<int, SharedCmp> c(SharedCmp(1));
    c = std::move(b);
    b.insert(4); b.insert(9);
    check(b.kth(0) == 9 && b.kth(1) == 4, "OrderedSet moved-from assign reuse");
    check(c.kth(0) == 5 && c.kth(2) == 1, "OrderedSet move assign target");
  }
  {
    blueberry::OrderedMultiset<int, add_op, zero_e, SharedCmp> a(SharedCmp(-1));
    a.insert(1); a.insert(5); a.insert(3);
    blueberry::OrderedMultiset<int, add_op, zero_e, SharedCmp> b(std::move(a));
    a.insert(2); a.insert(10);
    check(a.kth(0) == 10 && a.kth(1) == 2, "OrderedMultiset moved-from ctor reuse");
    check(b.kth(0) == 5 && b.kth(2) == 1, "OrderedMultiset move ctor target");
    blueberry::OrderedMultiset<int, add_op, zero_e, SharedCmp> c(SharedCmp(1));
    c = std::move(b);
    b.insert(4); b.insert(9);
    check(b.kth(0) == 9 && b.kth(1) == 4, "OrderedMultiset moved-from assign reuse");
    check(c.kth(0) == 5 && c.kth(2) == 1, "OrderedMultiset move assign target");
  }
  {
    blueberry::SkewHeap<int, SharedCmp> a(SharedCmp(-1));
    a.push(1); a.push(5); a.push(3);
    blueberry::SkewHeap<int, SharedCmp> b(std::move(a));
    a.push(2); a.push(10);
    check(a.top() == 10, "SkewHeap moved-from ctor reuse");
    check(b.top() == 5, "SkewHeap move ctor target");
    blueberry::SkewHeap<int, SharedCmp> c(SharedCmp(1));
    c = std::move(b);
    b.push(4); b.push(9);
    check(b.top() == 9, "SkewHeap moved-from assign reuse");
    check(c.top() == 5, "SkewHeap move assign target");
  }
  {
    blueberry::DoubleEndedPriorityQueue<int, SharedCmp> a(SharedCmp(-1));
    a.push(1); a.push(5); a.push(3);
    blueberry::DoubleEndedPriorityQueue<int, SharedCmp> b(std::move(a));
    a.push(2); a.push(10);
    check(a.min() == 10 && a.max() == 2, "DEPQ moved-from ctor reuse");
    check(b.min() == 5 && b.max() == 1, "DEPQ move ctor target");
    blueberry::DoubleEndedPriorityQueue<int, SharedCmp> c(SharedCmp(1));
    c = std::move(b);
    b.push(4); b.push(9);
    check(b.min() == 9 && b.max() == 4, "DEPQ moved-from assign reuse");
    check(c.min() == 5 && c.max() == 1, "DEPQ move assign target");
  }
  return 0;
}
