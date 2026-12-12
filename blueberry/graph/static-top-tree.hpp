#pragma once
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <vector>

namespace blueberry {
template<class V,class Path,class Point,auto add_vertex,auto add_edge,
         auto compress,auto rake,auto point_identity>
class StaticTopTree {
  struct Node {
    int kind,left=-1,right=-1,parent=-1,vertex=-1;
    Path path{};
    Point point{};
  };
  std::vector<V> values_;
  std::vector<Node> nodes_;
  std::vector<int> vertex_node_;
  int root_=-1;
  void pull(int i) {
    auto& n=nodes_[i];
    if(n.kind==0)n.path=add_vertex(values_[n.vertex],n.left==-1?point_identity():nodes_[n.left].point);
    if(n.kind==1)n.point=add_edge(nodes_[n.left].path);
    if(n.kind==2)n.path=compress(nodes_[n.left].path,nodes_[n.right].path);
    if(n.kind==3)n.point=rake(nodes_[n.left].point,nodes_[n.right].point);
  }
  int node(int kind,int left=-1,int right=-1,int vertex=-1) {
    int i=static_cast<int>(nodes_.size());nodes_.push_back(Node{kind,left,right,-1,vertex,{},{}});
    if(left!=-1)nodes_[left].parent=i;
    if(right!=-1)nodes_[right].parent=i;
    pull(i);return i;
  }
 public:
  StaticTopTree(const std::vector<std::vector<int>>& tree,const std::vector<V>& values,int root=0)
      : values_(values),vertex_node_(values.size(),-1) {
    const int n=size();assert(n>0 && tree.size()==values.size());
    assert(values.size()<=static_cast<std::size_t>(std::numeric_limits<int>::max()/4));
    assert(0<=root && root<n);
    std::vector<int> parent(n,-1),order,sub(n,1),heavy(n,-1);
    order.reserve(n);order.push_back(root);parent[root]=root;
    for(std::size_t i=0;i<order.size();++i){
      int v=order[i];for(int w:tree[v]){
        assert(0<=w && w<n);if(w==parent[v])continue;
        assert(parent[w]==-1);parent[w]=v;order.push_back(w);
      }
    }
    assert(static_cast<int>(order.size())==n);
    for(int i=n-1;i>0;--i){
      int v=order[i],p=parent[v];
      sub[p]+=sub[v];
      if(heavy[p]==-1 || sub[v]>=sub[heavy[p]])heavy[p]=v;
    }
    nodes_.reserve(values.size()*3);
    auto& items=order;
    std::vector<int> prefix(n+1);
    auto balance=[&](auto&& self,int l,int r,int kind)->int {
      if(l==r)return -1;
      if(l+1==r)return items[l];
      int target=prefix[l]+(prefix[r]-prefix[l])/2;
      int m=static_cast<int>(std::upper_bound(prefix.begin()+l,prefix.begin()+r,target)-prefix.begin())-1;
      int a=self(self,l,m,kind),b=items[m],c=self(self,m+1,r,kind);
      if(a!=-1)b=node(kind,a,b);
      if(c!=-1)b=node(kind,b,c);
      return b;
    };
    auto path=[&](auto&& self,int head,int start)->int {
      int end=start;
      for(int v=head;v!=-1;v=heavy[v]){
        int k=end;
        for(int w:tree[v])if(w!=parent[v] && w!=heavy[v]){
          items[k]=node(1,self(self,w,k));
          prefix[k+1]=prefix[k]+sub[w];++k;
        }
        int r=balance(balance,end,k,3);
        items[end]=vertex_node_[v]=node(0,r,-1,v);
        prefix[end+1]=prefix[k]+1;++end;
      }
      return balance(balance,start,end,2);
    };
    root_=path(path,root,0);
  }
  int size() const { return static_cast<int>(values_.size()); }
  V get(int v) const { assert(0<=v && v<size());return values_[v]; }
  void set(int v,const V& x) {
    assert(0<=v && v<size());values_[v]=x;
    for(int i=vertex_node_[v];i!=-1;i=nodes_[i].parent)pull(i);
  }
  Path all_prod() const { return nodes_[root_].path; }
};
}
