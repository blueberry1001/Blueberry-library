#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <fstream>
#include CANDIDATE

using namespace std;
using Edges = vector<pair<int,int>>;
template<class Run>
void measure(const string& name, int n, const Edges& edges, int batch, Run run) {
  const uint64_t expected = run();
  uint64_t sum = 0;
  auto start = chrono::steady_clock::now();
  auto cpu = clock();
  for (int i = 0; i < batch; ++i) sum += run();
  auto ticks = clock() - cpu;
  auto wall = chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now() - start).count();
  if (sum != batch * expected) throw runtime_error("unstable checksum");
  cout << name << ',' << n << ',' << edges.size() << ',' << batch << ',' << expected << ','
       << ticks * 1000000000LL / CLOCKS_PER_SEC << ',' << wall << '\n';
}
int main(){
 mt19937 rng(740);
 for(string key:{"random","dense"}){
  ifstream f("triangle-"+key+".txt");
  int n,m; f>>n>>m;
  Edges e(m);
  for(auto& [a,b]:e)f>>a>>b;
  if(key=="random"){
   for(int k=0;k<4;k++){
    if(k==1)sort(e.begin(),e.end());
    if(k==2)shuffle(e.begin(),e.end(),rng);
    if(k==3){
     e.clear();
     for(int i=0; i<n;++i)for(int j=i+1;j<n;++j)if(rng()%4==0)e.emplace_back(i,j);
     shuffle(e.begin(),e.end(),rng);
    }
    measure(key+to_string(k),n,e,256,[&]{
      uint64_t sum = 1;
      blueberry::enumerate_triangles(n,e,[&](int a,int b,int c){sum=sum*31+a+37*b+71*c;});
      return sum;
    });
   }
   f.clear();f.seekg(0);f>>n>>m;e.resize(m);
   for(auto& [a,b]:e)f>>a>>b;
   measure("count",n,e,128,[&]{
    uint64_t count=0;
    blueberry::enumerate_triangles(n,e,[&](int,int,int){++count;});
    return count;
   });
   measure("weighted",n,e,128,[&]{
    uint64_t sum=0;
    blueberry::enumerate_triangles(n,e,[&](int a,int b,int c){sum=(sum+uint64_t(a+135)*(b+1234)*(c+3512))%998244353;});
    return sum;
   });
  }else{
    measure(key,n,e,1,[&]{
      uint64_t sum = 1;
      blueberry::enumerate_triangles(n,e,[&](int a,int b,int c){sum=sum*31+a+37*b+71*c;});
      return sum;
    });
  }
 }
}
