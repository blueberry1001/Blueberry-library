#include "blueberry/data-structure/persistent-array.hpp"
#include <cstdio>
#include <ctime>
#include <cstdlib>
int main(int argc, char** argv) {
  if (argc != 2) return 1;
  int q = std::atoi(argv[1]);
  const auto start = std::clock();
  blueberry::PersistentArray<int> a(0);
  int v = 0;
  for (int i = 0; i < q; ++i) v = a.fork(v);
  std::printf("%.3f %d\n", 1000.0 * (std::clock()-start) / CLOCKS_PER_SEC, v);
}
