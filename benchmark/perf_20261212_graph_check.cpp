#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>
#include "blueberry/graph/biconnected-components.hpp"
#include "blueberry/graph/complement-components.hpp"
#include "blueberry/graph/cycle-detection.hpp"
#include "blueberry/graph/dijkstra.hpp"
#include "blueberry/graph/eulerian-trail.hpp"

using namespace std;
using namespace blueberry;
using Edges = vector<pair<int, int>>;
using Groups = vector<vector<int>>;

void check(bool ok, const char* what) {
  if (!ok) { cerr << "failed: " << what << '\n'; exit(1); }
}

template<bool Directed>
void trail() {
  Edges e{{0, 1}, {1, 2}, {2, 3}, {1, 1}};
  EulerianTrail<Directed> path(5, e, 0);
  check(path.exists() && path.vertices() == vector<int>{0, 1, 1, 2, 3} &&
        path.edges() == vector<int>{0, 3, 1, 2}, "Euler suffix");
  e.emplace_back(4, 4);
  EulerianTrail<Directed> split(5, e, 0);
  check(!split.exists() && split.vertices().empty() && split.edges().empty(), "Euler disconnected");
}

template<class T>
void distances() {
  constexpr T inf = numeric_limits<T>::max();
  for (int n : {256, 257}) {
    WeightedCsrGraph<T> g(n, {{0, 1, inf - 2}, {1, 0, 0}, {1, 0, inf}, {1, 2, 1},
                              {1, 3, 2}, {1, 4, inf}, {2, 1, 0}});
    auto r = dijkstra(g, 0);
    check(r.distance[0] == 0 && r.parent[0] == -1 && r.distance[1] == inf - 2 &&
          r.parent[1] == 0 && r.distance[2] == inf - 1 && r.parent[2] == 1, "back edges");
    check(r.distance[3] == inf && r.distance[4] == inf && dijkstra_path(g, 0, 4).second.empty(), "overflow");
  }
}

int main(int argc, char** argv) {
  const unsigned seed = argc > 1 ? strtoul(argv[1], nullptr, 10) : 20261212;
  mt19937 rng(seed);
  cerr << "perf_20261212_graph seed=" << seed << '\n';
  trail<true>(); trail<false>();
  distances<signed char>(); distances<int>(); distances<long long>(); distances<unsigned>();
  check(find_cycle<true>(6, {{0, 4}, {0, 2}, {2, 5}, {5, 2}}) == vector<int>{2, 3}, "sorted sources");
  check(find_cycle<true>(6, {{5, 2}, {0, 4}, {2, 5}, {0, 2}}) == vector<int>{2, 0}, "unsorted sources");
  check(find_cycle<false>(3, {{0, 1}, {1, 1}, {1, 2}}) == vector<int>{1}, "loop");
  check(find_cycle<false>(3, {{2, 1}, {1, 0}, {1, 2}}) == vector<int>{0, 2}, "parallel");
  Groups g{{1, 2, 5}, {0, 2, 3, 4, 6, 7}, {0, 1, 5}, {1, 5}, {1, 5}, {0, 2, 3, 4, 6, 7}, {1, 5}, {1, 5}};
  Edges e{{0, 1}, {1, 2}, {2, 1}, {2, 3}, {3, 4}, {4, 2}, {4, 5}};
  for (int i = 0; i < 32; ++i) {
    for (auto& row : g) shuffle(row.begin(), row.end(), rng);
    check(complement_components(g) == Groups{{0, 3, 4, 6, 7, 2}, {1, 5}}, "complement BFS order");
    shuffle(e.begin(), e.end(), rng);
    auto blocks = BiconnectedComponents(7, e).groups();
    for (auto& block : blocks) sort(block.begin(), block.end());
    sort(blocks.begin(), blocks.end());
    check(blocks == Groups{{0, 1}, {1, 2}, {2, 3, 4}, {4, 5}, {6}}, "bridges and parallel edges");
  }
}
