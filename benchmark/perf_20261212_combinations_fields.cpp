#include <blueberry/math/combinations.hpp>
#include <atcoder/modint>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
using namespace std;
using u64=uint64_t;
using u128=__uint128_t;
using A=atcoder::modint998244353;
using D=atcoder::dynamic_modint<0>;
template<class W, class U, U P> struct Field {
  U x=0;
  Field()=default;
  Field(int i):x(i){}
  U val()const{return x;}
  friend Field operator*(Field a,Field b){ a.x=static_cast<W>(a.x)*b.x%P;return a; }
  Field inv()const{
    Field a=*this,b=1;
    for(U e=P-2;e;e>>=1) {
      if(e&1)b=b*a;
      a=a*a;
    }
    return b;
  }
};
using F=Field<u64,uint32_t,998244353>;
using H=Field<u128,u64,18446744073709551557ULL>;
#ifdef CHECK_QUADRATIC
template<class W,class U,U P> struct Q {
 U x=0,y=0;
 Q()=default;
 Q(int a):x(a){}
 Q(U a,U b):x(a),y(b){}
 U val()const{if(y!=0)abort();return x;}
 friend Q operator*(Q a,int b){return {U(W(a.x)*b%P),U(W(a.y)*b%P)};}
 friend Q operator*(Q a,Q b){
   return {U((W(a.x)*b.x+W(P)*P-W(a.y)*b.y)%P),U((W(a.x)*b.y+W(a.y)*b.x)%P)};
 }
 Q inv()const{
   U a=(W(x)*x+W(y)*y)%P,b=1;
   for(U e=P-2;e;e>>=1){if(e&1)b=W(b)*a%P;a=W(a)*a%P;}
   return {U(W(x)*b%P),U(W(P-y)*b%P)};
 }
};
using Q32=Q<u64,uint32_t,1000000007>;
using Q61=Q<u128,u64,2305843009213693951ULL>;
#endif
template<class T> using C=blueberry::Combinations<T>;
struct Input {int n,begin,end;};
struct Op {int n,k;};
struct Test {
  const char *name;
  vector<Input> input;
  vector<Op> queries;
  Test(const char *tag,int lo,int hi,int times,int mult=0):name(tag) {
    mt19937 rng(132512);
    for(int i=0;i<times;++i){
      int n=lo+rng()%(hi-lo+1);
      int q=mult<0?-mult:n*mult;
      int first=queries.size();
      input.push_back({n,first,first+q});
      for(int j=0;j<q;++j) {
        int m=j%3?n:rng()%(n+1);
        int k=rng()%(m+1);
        if(j%19==1)k=-1;
        if(j%19==2)k=m+1;
        if(j%19==3)k=0;
        if(j%19==4)k=m;
        queries.push_back({m,k});
      }
    }
  }
  template<class T> void run(const char* type)const{
    u64 hash=0;
    auto start=chrono::steady_clock::now();
    auto t=clock();
    for(auto [n,first,last]:input){
      C<T> c(n);
      hash=hash*1000033+c.fact(n).val();
      hash=hash*1000033+c.inv_fact(n/3).val();
      for(int j=first;j<last;++j) {
        auto [m,k]=queries[j];
        hash=hash*1000033+(j&1?c.C(m,k):c.P(m,k)).val();
      }
    }
    double cpu=1e3*(clock()-t)/CLOCKS_PER_SEC;
    double wall=chrono::duration<double,milli>(chrono::steady_clock::now()-start).count();
    printf("%s %s %zu %zu %llu %.6f %.6f\n",name,type,input.size(),queries.size(),(unsigned long long)hash,cpu,wall);
  }
  void all()const{
#ifdef CHECK_QUADRATIC
    run<Q32>("q32");run<Q61>("q61");
#else
    run<A>("acl");run<D>("dyn");run<F>("f32");run<H>("f128");
#endif
  }
};
template<class T> void exhaustive(){
  mt19937 gen(1);
  auto output=[](u64 x){fwrite(&x,sizeof(x),1,stdout);};
  for(int n=0;n<=65;++n) {
    C<T> c(n);
    T x=1;
    for(int i=0;i<=n;++i){
      if(i)x=x*i;
      if(c.fact(i).val()!=x.val()||(c.inv_fact(i)*x).val()!=1)abort();
      output(c.fact(i).val());output(c.inv_fact(i).val());
      for(int k=-1;k<=i+1;++k) {output(c.C(i,k).val()); output(c.P(i,k).val());}
    }
  }
  for(int n:{127,128,129,1024,1025,10000,10001}){
    C<T> c(n);
    T x=1;
    for(int i=0;i<=n;++i) {
      if(i)x=x*i;
      if(c.fact(i).val()!=x.val()||(c.inv_fact(i)*x).val()!=1)abort();
      int k=gen()%(i+1);
      output(c.fact(i).val());output(c.inv_fact(i).val());
      output(c.C(i,k).val());output(c.P(i,k).val());
    }
  }
}
int main(int argc,char**){
 D::set_mod(998244353);
#ifdef CHECK_QUADRATIC
 if(argc>1){exhaustive<Q32>();exhaustive<Q61>();return 0;}
#else
 if(argc>1){exhaustive<A>();exhaustive<D>();exhaustive<F>();exhaustive<H>();return 0;}
#endif
 Test("N0",0,0,4096).all();
 Test("N1",1,1,4096).all();
 Test("N2",2,2,4096).all();
 Test("N3",3,3,4096).all();
 Test("N8",8,8,4096).all();
 Test("N16",16,16,4096).all();
 Test("N32",32,32,4096).all();
 Test("N64",64,64,2048).all();
 Test("N128",128,128,1024).all();
 Test("N256",256,256,512).all();
 Test("small",0,32,8192).all();
 Test("short",1,256,2000).all();
 Test("medium",257,4096,128).all();
 Test("moderate",4097,32768,16).all();
 Test("tinyq",0,32,4096,-3).all();
 Test("shortq",1,128,2048,1).all();
 Test("mediumq",129,4096,96,1).all();
 Test("manyq",64,1024,80,8).all();
}
