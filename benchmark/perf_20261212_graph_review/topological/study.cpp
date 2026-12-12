#include <algorithm>
#include <numeric>
#include <random>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <string>
#include <cassert>
#include <cstddef>
#include <limits>
#include <optional>
#include <vector>
#include <utility>

namespace blueberry {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  assert(graph.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) {
    assert(0 <= v && v < n); ++indegree[v];
  }
  std::vector<int> order;
  order.reserve(n);
  for (int v = 0; v < n; ++v) if (!indegree[v]) order.push_back(v);
  for (std::size_t i = 0; i < order.size(); ++i)
    for (int v : graph[order[i]]) if (--indegree[v] == 0) order.push_back(v);
  if (order.size() != graph.size()) return std::nullopt;
  return order;
}
}

#ifdef TOPO_HYBRID
namespace c1 {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) ++indegree[v];
  std::vector<int> order(n);
  std::size_t tail = 0;
  for (int v = 0; v < n; ++v) {
    order[tail] = v;
    tail += indegree[v] == 0;
  }
  for (std::size_t head = 0; tail < graph.size(); ++head) {
    if (head == tail) return std::nullopt;
    const auto& row = graph[order[head]];
    if (head+1 == tail) {
      for (int v : row) if (--indegree[v] == 0) order[tail++] = v;
    } else {
      for (int v : row) {
        order[tail] = v;
        tail += --indegree[v] == 0;
      }
    }
  }
  return order;
}
}

namespace c2 {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) ++indegree[v];
  std::vector<int> order(n);
  std::size_t tail = 0;
  for (int v = 0; v < n; ++v) {
    order[tail] = v;
    tail += indegree[v] == 0;
  }
  for (std::size_t head = 0; tail < graph.size(); ++head) {
    if (head == tail) return std::nullopt;
    const auto& row = graph[order[head]];
    if (row.size() >= tail - head) {
      for (int v : row) if (--indegree[v] == 0) order[tail++] = v;
    } else {
      for (int v : row) {
        order[tail] = v;
        tail += --indegree[v] == 0;
      }
    }
  }
  return order;
}
}

namespace c3 {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) ++indegree[v];
  std::vector<int> order(n);
  std::size_t tail = 0;
  for (int v = 0; v < n; ++v) {
    order[tail] = v;
    tail += indegree[v] == 0;
  }
  for (std::size_t head = 0; tail < graph.size(); ++head) {
    if (head == tail) return std::nullopt;
    const auto& row = graph[order[head]];
    if (row.size() >= tail - head || n < 64) {
      for (int v : row) if (--indegree[v] == 0) order[tail++] = v;
    } else {
      for (int v : row) {
        order[tail] = v;
        tail += --indegree[v] == 0;
      }
    }
  }
  return order;
}
}

namespace c4 {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) ++indegree[v];
  std::vector<int> order(n);
  std::size_t tail = 0;
  for (int v = 0; v < n; ++v) {
    order[tail] = v;
    tail += indegree[v] == 0;
  }
  const bool narrow = tail < 2;
  for (std::size_t head = 0; tail < graph.size(); ++head) {
    if (head == tail) return std::nullopt;
    if (narrow) {
      for (int v : graph[order[head]]) if (--indegree[v] == 0) order[tail++] = v;
    } else for (int v : graph[order[head]]) {
      order[tail] = v;
      tail += --indegree[v] == 0;
    }
  }
  return order;
}
}

#else
namespace c1 {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) ++indegree[v];
  std::vector<int> order(n);
  std::size_t tail = 0;
  for (int v = 0; v < n; ++v) {
    order[tail] = v;
    tail += indegree[v] == 0;
  }
  for (std::size_t head = 0; tail < graph.size(); ++head) {
    if (head == tail) return std::nullopt;
    for (int v : graph[order[head]]) {
      order[tail] = v;
      tail += --indegree[v] == 0;
    }
  }
  return order;
}
}

namespace c2 {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) ++indegree[v];
  std::vector<int> order(n);
  std::size_t tail = 0;
  for (int v = 0; v < n; ++v) {
    order[tail] = v;
    tail += indegree[v] == 0;
  }
  for (std::size_t head = 0; tail < graph.size(); ++head) {
    if (head == tail) return std::nullopt;
    for (int v : graph[order[head]]) {
      if (--indegree[v] == 0) order[tail++] = v;
    }
  }
  return order;
}
}

namespace c3 {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) ++indegree[v];
  std::vector<int> order(n);
  std::size_t tail = 0;
  for (int v = 0; v < n; ++v) {
    if (indegree[v] == 0) order[tail++] = v;
  }
  for (std::size_t head = 0; tail < graph.size(); ++head) {
    if (head == tail) return std::nullopt;
    for (int v : graph[order[head]]) {
      order[tail] = v;
      tail += --indegree[v] == 0;
    }
  }
  return order;
}
}

namespace c4 {
inline std::optional<std::vector<int>> topological_sort(const std::vector<std::vector<int>>& graph) {
  const int n = static_cast<int>(graph.size());
  std::vector<std::size_t> indegree(n);
  for (const auto& row : graph) for (int v : row) ++indegree[v];
  std::vector<int> order;
  order.reserve(n);
  for (int v = 0; v < n; ++v) if (!indegree[v]) order.push_back(v);
  for (std::size_t i = 0; order.size() < graph.size(); ++i) {
    if (i == order.size()) return std::nullopt;
    for (int v : graph[order[i]]) if (--indegree[v] == 0) order.push_back(v);
  }
  return order;
}
}

#endif
using namespace std;
using Graph=vector<vector<int>>;
using Fn=optional<vector<int>>(*)(const Graph&);
#ifdef TOPO_HYBRID
pair<string,Fn> versions[]={{"base",blueberry::topological_sort},{"last",c1::topological_sort},{"gap",c2::topological_sort},{"tiny",c3::topological_sort},{"once",c4::topological_sort}};
#else
pair<string,Fn> versions[]={{"base",blueberry::topological_sort},{"both",c1::topological_sort},{"init",c2::topological_sort},{"edge",c3::topological_sort},{"early",c4::topological_sort}};
#endif
constexpr int k=size(versions);
void check(const Graph& g){
 auto a=versions[0].second(g);
 for(int i=1;i<k;i++)if(versions[i].second(g)!=a){fprintf(stderr,"mismatch n=%zu\n",g.size());exit(1);}
}
void test(){
 for(int n=0;n<=4;n++)for(int mask=0;mask<(1<<(n*n));mask++){
  Graph g(n);for(int u=0;u<n;u++)for(int v=0;v<n;v++)if(mask>>(u*n+v)&1)g[u].push_back(v);
  check(g);
 }
 mt19937 rng(20261212);
 for(int i=0;i<5000;i++){
  int n=1+rng()%64;
  Graph g(n); vector<int> p(n); iota(p.begin(),p.end(),0); shuffle(p.begin(),p.end(),rng);
  int m=rng()%(n*10+1);
  for(int j=0;j<m;j++){
   int a=rng()%n,b=rng()%n;
   if(i%2){if(a>b)swap(a,b);if(a==b)continue;}
   g[p[a]].push_back(p[b]);
  }
  check(g);
 }
 puts("OK");
}
void measure(string name,const Graph& g,int reps){
 check(g);
 int n=g.size(),batch=n<100?3000:1;
 int m=0; for(auto& row:g)m+=row.size();
 vector<vector<double>> data(k);
 for(int r=0;r<=reps;r++){
  uint64_t ref=0;
  for(int i=0;i<k;i++){
   int t=(r+i)%k; auto f=versions[t].second;
   uint64_t sum=0;
   timespec a,b;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&a);
   for(int j=0;j<batch;j++){
    auto ans=f(g);
    if(ans)sum=sum*31u+ans->size()+ans->front()*3u+ans->back();
   }
   clock_gettime(CLOCK_THREAD_CPUTIME_ID,&b);
   auto us=((b.tv_sec-a.tv_sec)*1e6+(b.tv_nsec-a.tv_nsec)*1e-3)/batch;
   if(!i)ref=sum;
   else if(sum!=ref)exit(2);
   if(r){
    data[t].push_back(us);
    fprintf(stderr,"%s,%d,%d,%d,%s,%d,%.5f\n",name.c_str(),n,m,batch,versions[t].first.c_str(),r,us);
   }
  }
 }
 for(auto& a:data)sort(a.begin(),a.end());
 printf("%-10s %5d %6d %.3fus",name.c_str(),n,m,data[0][reps/2]);
 for(int i=1;i<k;i++)printf(" %s %.3f",versions[i].first.c_str(),data[i][reps/2]/data[0][reps/2]);
 puts("");
}
int main(int argc,char**argv){
 int reps=argc>1?atoi(argv[1]):7;
 if(!reps){test();return 0;}
 for(string shape:{"tiny","path","shuffled","star","fanin","none","sparse","random","layered","parallel","dense","loops","cycle","partial","bip"}){
  int n=shape=="tiny"?12:shape=="dense"||shape=="bip"?800:20000;
  Graph g(n);
  mt19937 gen(20260918);
  vector<int> p(n);iota(p.begin(),p.end(),0);if(shape=="shuffled"||shape=="sparse")shuffle(p.begin(),p.end(),gen);
  if(shape=="tiny"||shape=="sparse"||shape=="random"){
   for(int i=0;i<n*(shape=="sparse"?2:5);++i) {
    int a=gen()%n,b=gen()%n; if(a==b)continue;if(a>b)swap(a,b);
    g[p[a]].push_back(p[b]);
   }
  } else if(shape=="layered"){
   for(int i=0;i<n-100;i++)for(int j=0;j<5;j++)g[i].push_back((i/100+1)*100+gen()%100);
  } else if(shape=="dense"||shape=="bip"){
   for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(shape=="dense"||(i<n/2&&j>=n/2))g[i].push_back(j);
  } else if(shape=="loops"){
   for(int i=0;i<n;i++)g[i].push_back(i);
  } else if(shape!="none"){
   for(int i=1;i<n;i++)for(int j=0;j<(shape=="parallel"?8:1);j++)g[shape=="star"?0:p[i-1]].push_back(shape=="fanin"?n-1:p[i]);
   if(shape=="cycle")g[n-1].push_back(0);
   if(shape=="partial")g[n-1].push_back(n*3/4);
  }
  measure(shape,g,reps);
 }
}
