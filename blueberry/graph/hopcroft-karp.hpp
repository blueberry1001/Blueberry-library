#pragma once

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <utility>
#include <vector>

namespace blueberry {

class HopcroftKarp {
 public:
  HopcroftKarp(int left_n, int right_n, const std::vector<std::pair<int, int>>& edges) {
    left_.assign(left_n, -1);
    right_.assign(right_n, -1);
    if (edges.empty()) return;
    offset_.assign(static_cast<std::size_t>(left_n) + 1, 0);
    for (const auto& [u, v] : edges) {
      ++offset_[u + 1];
    }
    for (int u = 0; u < left_n; ++u) offset_[u + 1] += offset_[u];
    adjacency_.resize(edges.size());
    auto next = offset_;
    for (const auto& [u, v] : edges) adjacency_[next[u]++] = v;

    for (int u = 0; u < left_n; ++u) {
      for (std::size_t i = offset_[u]; i < offset_[u + 1]; ++i) {
        const int v = adjacency_[i];
        if (right_[v] == -1) {
          left_[u] = v; right_[v] = u;
          if (++size_ == right_n) return;
          break;
        }
      }
    }
    if (size_ == left_n) return;

    std::vector<int> distance(left_n), queue, path;
    queue.reserve(left_n);
    path.reserve(left_n);
    for (int u = 0; u < left_n; ++u)
      if (left_[u] == -1 && offset_[u] != offset_[u + 1]) queue.push_back(u);
    while (!queue.empty()) {
      std::fill(distance.begin(), distance.end(), -1);
      for (int u : queue) distance[u] = 0;
      const auto roots = queue.size();
      int shortest = 0;
      for (std::size_t head = 0; head < queue.size() && !shortest; ++head) {
        const int u = queue[head];
        for (std::size_t i = offset_[u]; i < offset_[u + 1]; ++i) {
          const int mate = right_[adjacency_[i]];
          if (mate == -1) { shortest = distance[u] + 1; break; }
          if (distance[mate] == -1) {
            distance[mate] = distance[u] + 1;
            queue.push_back(mate);
          }
        }
      }
      if (!shortest) break;
      std::size_t pending = 0;
      for (std::size_t k = 0; k < roots; ++k) {
        const int root = queue[k];
        path.push_back(root);
        next[root] = offset_[root];
        while (!path.empty()) {
          const int u = path.back(), depth = static_cast<int>(path.size());
          auto& i = next[u];
          if (i == offset_[u + 1]) {
            distance[u] = -1;
            path.pop_back();
            continue;
          }
          int v = adjacency_[i++];
          const int mate = right_[v];
          if (mate == -1) {
            if (depth != shortest) continue;
            while (!path.empty()) {
              const int x = path.back();
              path.pop_back();
              right_[v] = x;
              v = std::exchange(left_[x], v);
              distance[x] = -1;
            }
            ++size_;
          } else if (depth < shortest && distance[mate] == depth) {
            next[mate] = offset_[mate];
            path.push_back(mate);
          }
        }
        if (left_[root] == -1) queue[pending++] = root;
      }
      if (size_ == right_n) break;
      queue.resize(pending);
    }
  }

  int size() const { return size_; }
  int left_match(int u) const {
    return left_[u];
  }
  int right_match(int v) const {
    return right_[v];
  }
  std::vector<std::pair<int, int>> pairs() const {
    std::vector<std::pair<int, int>> result;
    result.reserve(size_);
    for (int u = 0; u < static_cast<int>(left_.size()); ++u)
      if (left_[u] != -1) result.emplace_back(u, left_[u]);
    return result;
  }
  std::pair<std::vector<int>, std::vector<int>> min_vertex_cover() const {
    if (!size_) return {};
    if (size_ == static_cast<int>(left_.size())) {
      std::vector<int> all(size_);
      std::iota(all.begin(), all.end(), 0);
      return {std::move(all), std::vector<int>{}};
    }
    std::vector<unsigned char> seen_left(left_.size()), seen_right(right_.size());
    std::vector<int> queue;
    queue.reserve(left_.size());
    for (int u = 0; u < static_cast<int>(left_.size()); ++u) if (left_[u] == -1) {
      seen_left[u] = true;
      queue.push_back(u);
    }
    for (std::size_t head = 0; head < queue.size(); ++head) {
      const int u = queue[head];
      for (std::size_t i = offset_[u]; i < offset_[u + 1]; ++i) {
        const int v = adjacency_[i];
        if (left_[u] == v || seen_right[v]) continue;
        seen_right[v] = true;
        const int mate = right_[v];
        if (mate != -1 && !seen_left[mate]) {
          seen_left[mate] = true;
          queue.push_back(mate);
        }
      }
    }
    std::pair<std::vector<int>, std::vector<int>> result;
    result.first.reserve(left_.size() - queue.size());
    for (int u = 0; u < static_cast<int>(left_.size()); ++u) if (!seen_left[u]) result.first.push_back(u);
    if (result.first.size() < static_cast<std::size_t>(size_)) {
      result.second.reserve(size_ - result.first.size());
      for (int v = 0; v < static_cast<int>(right_.size()); ++v) if (seen_right[v]) result.second.push_back(v);
    }
    return result;
  }

 private:
  int size_ = 0;
  std::vector<int> left_, right_, adjacency_;
  std::vector<std::size_t> offset_;
};

}
