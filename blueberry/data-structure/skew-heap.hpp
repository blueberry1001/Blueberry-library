#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace blueberry {
template <class T, class Compare = std::less<T>>
class SkewHeap {
  struct Node { T value; Node* left = nullptr; Node* right = nullptr; };
  Node* root_ = nullptr;
  std::size_t size_ = 0;
  Compare compare_;
  Node* meld_nodes(Node* a, Node* b) {
    Node* result = nullptr;
    Node** link = &result;
    while (a && b) {
      if (compare_(b->value, a->value)) std::swap(a, b);
      *link = a;
      Node* next = a->right;
      a->right = a->left; link = &a->left; a = next;
    }
    *link = a ? a : b;
    return result;
  }
 public:
  explicit SkewHeap(Compare compare = {}) : compare_(std::move(compare)) {}
  SkewHeap(const SkewHeap&) = delete;
  SkewHeap& operator=(const SkewHeap&) = delete;
  SkewHeap(SkewHeap&& other) noexcept(std::is_nothrow_move_constructible_v<Compare>)
      : root_(std::exchange(other.root_, nullptr)), size_(std::exchange(other.size_, 0)),
        compare_(std::move(other.compare_)) {}
  SkewHeap& operator=(SkewHeap&& other) noexcept(std::is_nothrow_move_assignable_v<Compare>) {
    if (this != &other) {
      clear(); compare_ = std::move(other.compare_);
      root_ = std::exchange(other.root_, nullptr); size_ = std::exchange(other.size_, 0);
    }
    return *this;
  }
  ~SkewHeap() { clear(); }
  std::size_t size() const { return size_; }
  bool empty() const { return root_ == nullptr; }
  const T& top() const { return root_->value; }
  void push(const T& value) {
    auto node = std::make_unique<Node>(Node{value});
    root_ = meld_nodes(root_, node.get());
    node.release();
    ++size_;
  }
  void pop() {
    Node* old = root_; root_ = meld_nodes(old->left, old->right); delete old; --size_;
  }
  void meld(SkewHeap& other) {
    if (this == &other) return;
    root_ = meld_nodes(root_, other.root_); size_ += other.size_;
    other.root_ = nullptr; other.size_ = 0;
  }
  void clear() {
    while (root_) {
      if (root_->left) {
        Node* child = root_->left; root_->left = child->right;
        child->right = root_; root_ = child;
      } else { Node* next = root_->right; delete root_; root_ = next; }
    }
    size_ = 0;
  }
};
}
