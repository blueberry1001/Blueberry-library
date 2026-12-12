#include <blueberry/math/linear-recurrence.hpp>
#include <atcoder/modint>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <vector>
#include <iostream>
#include <random>
#include <string>
using namespace std;
using u32=uint32_t;
using u64=uint64_t;
using Z=atcoder::modint1000000007;
constexpr int M=50;
constexpr u32 P=1000000007;
struct Matrix {u32 a[M][M];};
using Vec=array<u32,M>;

template<int B> void square(const Matrix& a, Matrix& b, int n) {
  for(int i=0;i<n;++i){
    u64 s[M]{};
    for(int l=0;l<n;l+=B){
      for(int t=l;t<min(l+B,n);++t)if(const u64 x=a.a[i][t]){
        for(int j=0;j<n;++j)s[j]+=x*a.a[t][j];
      }
      if(l+B<n)for(int j=0;j<n;++j)s[j]%=P;
    }
    for(int j=0;j<n;++j)b.a[i][j]=s[j]%P;
  }
}
template<int B> u32 power(const Matrix& input,int n,u64 k) {
  Matrix x,y;
  Vec v{},w{};
  const Matrix* a=&input;
  bool first=true;
  while(k){
    if(k&1){
      u32 any=0;
      for(int i=0;i<n;++i){
        u64 s=0;
        if(first) {
          for(int j=0;j<n;++j)s+=a->a[i][j];
        }else {
          for(int l=0;l<n;l+=B){
            for(int j=l;j<min(l+B,n);++j)s+=u64(a->a[i][j])*v[j];
            if(l+B<n)s%=P;
          }
        }
        w[i]=s%P;
        any|=w[i];
      }
      if(!any)return 0;
      first=false;v=w;
    }
    k>>=1;
    if(k){
      Matrix* to=a==&x?&y:&x;
      square<B>(*a,*to,n);
      a=to;
    }
  }
  if(first)return n;
  u64 s=0;
  for(int i=0;i<n;++i)s+=v[i];
  return s%P;
}
u32 rec(const Matrix& a, int n, u64 k) {
  std::vector<std::vector<int>> edges(n);
  for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j)
    if (a.a[i][j]) edges[i].push_back(j);
  std::vector<Z> s(std::min<std::uint64_t>(2 * n, k + 1)), v(n, 1);
  s[0] = n;
  for (std::size_t t = 1; t < s.size(); ++t) {
    std::vector<Z> next(n);
    for (int i = 0; i < n; ++i) {
      for (int j : edges[i]) next[i] += v[j];
      s[t] += next[i];
    }
    v.swap(next);
  }
  if (k >= s.size()) {
    auto c = blueberry::berlekamp_massey(s);
    s.resize(c.size());
    return blueberry::linear_recurrence_kth(s, c, k).val();
  }
  return s[k].val();
}
u32 dp(const Matrix& a,int n,int k) {
  vector<Z> state(n,1);
  for(int t=0;t<k;++t){
    vector<Z> next(n);
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)if(a.a[i][j])next[j]+=state[i];
    state.swap(next);
  }
  Z ans=0;
  for(auto x:state)ans+=x;
  return ans.val();
}
Matrix graph(int n,const string& shape,u32 seed){
  mt19937 gen(seed);
  Matrix a{};
  for(int i=0;i<n;++i)for(int j=0;j<n;++j)if(i!=j){
    if(shape=="dense") a.a[i][j]=1;
    if(shape=="sparse") a.a[i][j]=j==(i+1)%n||gen()%n==0;
    if(shape=="cycle") a.a[i][j]=j==(i+1)%n;
    if(shape=="random") a.a[i][j]=gen()%2;
    if(shape=="dag") a.a[i][j]=j>i&&gen()%2;
  }
  return a;
}
void validate(){
  constexpr u64 K=1000000000000000000ULL;
  int total=0,brute=0;
  auto check=[&](const Matrix& a,int n,u64 k,bool complete=false){
    ++total;
    u32 val=rec(a,n,k);
    if(power<16>(a,n,k)!=val || power<8>(a,n,k)!=val)abort();
    if(k<=1000){++brute;if(dp(a,n,k)!=val)abort();}
    if(complete&&(n*Z(n-1).pow(k)).val()!=int(val))abort();
  };
  for(int n=1;n<=3;++n)for(int b=0;b<(1<<(n*(n-1)));++b){
    Matrix a{};
    int r=b;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)if(i!=j){a.a[i][j]=r&1;r>>=1;}
    for(int k=0;k<=2*n+2;++k)check(a,n,k);
    check(a,n,K);check(a,n,K-1);
  }
  mt19937_64 seed(20261212);
  for(int n=1;n<=50;++n){
    const string types[]={"random","sparse","zero","dense","cycle","dag"};
    for(int t=0;t<6;++t){
      auto a=graph(n,types[t],seed());
      for(u64 k:array<u64,9>{0,1,2ull*n-1,2ull*n,2ull*n+1,1000,K,seed()%K,seed()%1000}) check(a,n,k,t==3);
    }
  }
  printf("Checked %d, brute %d\n",total,brute);
}

int main(int argc, char** argv) {
  if (argc == 1) {
    validate();
    return 0;
  }
  if (argc == 2) {
    int n;
    u64 k;
    if (!(cin >> n >> k) || n < 1 || n > M || k > 1000000000000000000ULL) return 2;
    Matrix a{};
    for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j)
      if (!(cin >> a.a[i][j]) || a.a[i][j] > 1) return 2;
    cout << rec(a,n,k) << '\n';
    return 0;
  }
  if (argc != 6) return 1;
  const int n = stoi(argv[1]), calls = stoi(argv[4]);
  const u64 k = stoull(argv[2]);
  const string shape = argv[3], method = argv[5];
  if (n < 1 || n > M || calls < 1 || k > 1000000000000000000ULL) return 2;
  vector<Matrix> inputs;
  inputs.reserve(calls);
  for (int i = 0; i < calls; ++i) inputs.push_back(graph(n,shape,20261212 + 37*n + i));
  auto solve = method == "rec" ? rec : method == "pow16" ? power<16> : power<8>;
  u64 hash = 0;
  auto start = chrono::steady_clock::now();
  const auto before = clock();
  for (const auto& a : inputs) hash = hash * 1000003 + solve(a,n,k);
  const auto after = clock();
  const double wall = chrono::duration<double,milli>(chrono::steady_clock::now()-start).count();
  cout << hash << ' ' << (after-before)*1000.0/CLOCKS_PER_SEC << ' ' << wall << '\n';
}
