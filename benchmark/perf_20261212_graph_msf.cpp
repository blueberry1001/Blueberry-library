#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
#include "blueberry/graph/minimum-spanning-forest.hpp"

#ifdef MSF_HEAP
#include <cstddef>
#include <cstdlib>
#include <new>

namespace {
struct alignas(std::max_align_t) Header { std::size_t bytes; };
bool tracking = false;
std::size_t live = 0, peak = 0;
}

void* operator new(std::size_t n) {
  if (n > SIZE_MAX - sizeof(Header)) throw std::bad_alloc();
  auto* p = static_cast<Header*>(std::malloc(sizeof(Header) + n));
  if (!p) throw std::bad_alloc();
  p->bytes = tracking ? n : 0;
  live += p->bytes;
  peak = std::max(peak, live);
  return p + 1;
}

[[gnu::noinline]] void operator delete(void* ptr) noexcept {
  if (!ptr) return;
  auto* p = static_cast<Header*>(ptr) - 1;
  live -= p->bytes;
  std::free(p);
}

void operator delete(void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
#endif

using namespace std;
using Edges = vector<tuple<int, int, long long>>;

void run(const string& shape, int n, const Edges& edges, int batch) {
#ifdef MSF_HEAP
  (void)batch;
  if (live) throw runtime_error("unexpected live allocation");
  peak = 0;
  tracking = true;
#endif
  auto ref = blueberry::minimum_spanning_forest(n, edges);
#ifdef MSF_HEAP
  tracking = false;
  if (live != ref.second.capacity() * sizeof(int)) throw runtime_error("unexpected retained bytes");
#endif
  uint64_t checksum = ref.first;
  for (int id : ref.second) checksum = checksum * 1000003 + id;
#ifdef MSF_HEAP
  cout << shape << ',' << n << ',' << edges.size() << ',' << checksum << ',' << peak << '\n';
#else
  auto start = chrono::steady_clock::now();
  auto cpu = clock();
  for (int i = 0; i < batch; ++i) {
    auto [total, ids] = blueberry::minimum_spanning_forest(n, edges);
    if (total != ref.first || ids.size() != ref.second.size()) throw runtime_error(shape);
  }
  auto ticks = clock() - cpu;
  auto wall = chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now() - start).count();
  cout << shape << ',' << n << ',' << edges.size() << ',' << batch << ',' << checksum << ','
       << ticks * 1000000000LL / CLOCKS_PER_SEC << ',' << wall << '\n';
#endif
}

int main() {
#ifdef MSF_HEAP
  cout << "case,n,m,checksum,peak_bytes\n";
#endif
  for (string shape : {"tiny", "complete", "random", "half", "chain", "hub", "few", "equal", "extreme",
                       "wide44", "negative", "descending", "sparse", "m8191", "m8192", "m32767", "m32768",
                       "bias-below", "bias-at", "bias-large", "many-isolates", "narrow4095", "narrow4096"}) {
    mt19937 rng(20261212);
    int n = 100000, m = 500000;
    if (shape == "tiny") n = 20, m = 80;
    if (shape == "complete") n = 1000, m = n * (n - 1) / 2;
    if (shape == "chain" || shape == "hub") n = 500000, m = n - 1;
    if (shape == "sparse") n = 23000, m = 8192;
    if (shape == "many-isolates") n = 1200000, m = 16384;
    if (shape.starts_with("m") && shape != "many-isolates") m = stoi(shape.substr(1)), n = m + 1;
    if (shape.starts_with("bias")) m = shape == "bias-large" ? 131072 : 32769, n = m + 1;
    Edges edges;
    edges.reserve(m);
    if (shape == "complete") {
      for (int i = 0; i < n; ++i) for (int j = 0; j < i; ++j) edges.emplace_back(i, j, rng() % 1000000001);
    } else for (int i = 0; i < m; ++i) {
      int u = i < n - 1 ? i : int(rng() % n), v = i < n - 1 ? i + 1 : int(rng() % n);
      long long w = int64_t(rng()) + INT32_MIN;
      if (shape == "random" || shape == "half") {
        int active = shape == "random" ? n : n / 2;
        u = rng() % active; v = rng() % active;
      }
      if (shape == "hub") u = 0;
      if (shape == "few") w = int(rng() % 3) - 1;
      if (shape == "equal") w = -17;
      if (shape == "extreme") w = i % 2 ? INT32_MIN : INT32_MAX;
      if (shape == "wide44") w *= 4096;
      if (shape == "negative") w = -1 - int(rng() % 200000);
      if (shape == "descending") w = m - i;
      if (shape.starts_with("narrow")) {
        int span = shape == "narrow4095" ? 4095 : 4096;
        w = INT32_MIN + int(rng() % (span + 1));
        if (i < 2) w = INT32_MIN + span * i;
      }
      if (shape.starts_with("bias")) {
        int width = m / 4 - (shape != "bias-at");
        int bucket = i < width ? 0 : 1 + (i - width) % 255;
        w = INT32_MIN + (int64_t(bucket) << 24) + (rng() & 0xffffff);
        if (i == 0) w = INT32_MIN;
        if (i == m - 1) w = INT32_MAX;
      }
      edges.emplace_back(u, v, w);
    }
    if (shape != "descending" && shape != "complete") shuffle(edges.begin(), edges.end(), rng);
    run(shape, n, edges, max(1, 80000 / m));
  }
}
