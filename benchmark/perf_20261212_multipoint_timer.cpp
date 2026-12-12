#include <chrono>
#include <cstdio>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char** argv) {
  using namespace std::chrono;
  if (argc != 2) return 1;
  auto start = steady_clock::now();
  int pid = fork();
  if (pid == 0) {
    execl(argv[1], argv[1], nullptr);
    _exit(127);
  }
  int status;
  rusage usage{};
  if (pid < 0 || wait4(pid, &status, 0, &usage) != pid || status != 0) return 2;
  std::fprintf(stderr, "%.4f %ld\n", duration<double, std::milli>(steady_clock::now() - start).count(),
               usage.ru_maxrss);
}
