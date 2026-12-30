---
title: Heavy Light Decomposition
documentation_of: //blueberry/graph/heavy-light-decomposition.hpp
---

[カテゴリへ戻る]({{ '/categories/graph.html' | relative_url }}) · [共通ガイド]({{ '/guide.html' | relative_url }})

## 概要

静的な根付き木をHLDで分解し、頂点・辺のパスをO(log N)個の半開区間に、部分木を1個の半開区間に変換します。値の保持にはACLの`segtree`・`lazy_segtree`・`fenwick_tree`などを組み合わせます。

Nを頂点数とすると、構築時間・メモリはO(N)です。入力はN>=1の連結な木で、無向隣接リストまたは根から辿れる親→子リストを渡します。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`HLD`](#construct) | O(N) |
| [`hld.size`](#size) | O(1) |
| [`hld.root`](#root) | O(1) |
| [`hld.parent`](#parent) | O(1) |
| [`hld.depth`](#depth) | O(1) |
| [`hld.subtree_size`](#subtree-size) | O(1) |
| [`hld.head`](#head) | O(1) |
| [`hld.in`](#in) | O(1) |
| [`hld.out`](#out) | O(1) |
| [`hld.vertex_at`](#vertex-at) | O(1) |
| [`hld.edge_index`](#edge-index) | O(1) |
| [`hld.subtree_range`](#subtree-range) | O(1) |

<details class="extra-operations" markdown="1">
<summary>その他の操作・型</summary>

| 操作 | 計算量 |
| --- | --- |
| [`hld.is_ancestor`](#is-ancestor) | O(1) |
| [`hld.lca`](#lca) | O(log N) |
| [`hld.kth_ancestor`](#kth-ancestor) | O(log N) |
| [`hld.kth`](#kth) | O(log N) |
| [`hld.distance`](#distance) | O(log N) |
| [`hld.jump`](#jump) | O(log N) |
| [`hld.path_query`](#path-query) | O(log N) callbacks |
| [`hld.vertex_query`](#vertex-path-query) | O(log N) callbacks |
| [`hld.edge_query`](#edge-query) | O(log N) callbacks |
| [`hld.vertex_query`](#single-vertex-query) | O(1) callback |
| [`hld.subtree_query`](#subtree-query) | O(1) callback |

</details>

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- 頂点vの値は`in(v)`、親からvへの辺の値も`in(v)`に置きます。根に対応する辺はありません。
- `HeavyLightDecomposition`の短縮名として`HLD`も利用できます。

## 操作の補足 {#操作の補足}

- 区間callback自身の処理時間は操作一覧の計算量に含めません。

## 統合時の移行注意 {#統合時の移行注意}

- 先行PR #5では`path_query`・`subtree_query`の末尾boolは`vertex=true`でした。統合版はTree PR #9に統一し、`edge=false`（頂点）、`edge=true`（辺）です。
- 引数省略時の動作は同じですが、#5で末尾boolを明示したコードは値を反転してください。
- パスは`vertex_query(u,v,f)`・`edge_query(u,v,f)`を使うと意味が明確になります。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <vector>
#include "blueberry/graph/heavy-light-decomposition.hpp"
int main() {
  std::vector<std::vector<int>> tree{{1, 2}, {0, 3}, {0}, {1}};
  blueberry::HLD hld(tree);
  std::vector<int> value{10, 20, 30, 40};
  std::vector<int> base(4);
  for (int v = 0; v < 4; ++v) base[hld.in(v)] = value[v];
  int sum = 0;
  hld.vertex_query(2, 3, [&](int l, int r) {
    for (int i = l; i < r; ++i) sum += base[i];
  });
  assert(sum == 100);
  assert(hld.lca(2, 3) == 0);
  assert(hld.jump(2, 3, 2) == 1);
}
```
{% endraw %}

<details class="api-operation" id="construct" markdown="1">
<summary><code>HLD hld(tree, root = 0)</code> — O(N)</summary>

幅優先順を逆にたどって部分木サイズと heavy child を決めます。最大サイズの子が複数ある場合は隣接リストの先頭側を優先します。各部分木の区間では親の直後を heavy child に割り当て、残りの子の部分木は隣接リスト順に右端から配置します。メモリは O(N) です。

探索中に未処理の頂点が常に 1 個以下なら、木全体が根から始まる 1 本の鎖です。この場合は幅優先順をそのまま使い、各頂点の部分木サイズは `N - in(v)` です。頂点番号が順番に並んでいる必要はありません。

{% raw %}
```cpp
blueberry::HLD hld(tree, 0);
```
{% endraw %}

注意点: `tree` は N>=1 の連結な木、`root` は `[0,N)`。構築後の木の変更は反映されません。

</details>

<details class="api-operation" id="size" markdown="1">
<summary><code>int hld.size() const</code> — O(1)</summary>

頂点数 N を返します。

{% raw %}
```cpp
int n = hld.size();
```
{% endraw %}

注意点: 構築後に値は変化しません。

</details>

<details class="api-operation" id="root" markdown="1">
<summary><code>int hld.root() const</code> — O(1)</summary>

構築時に指定した根を返します。

{% raw %}
```cpp
int root = hld.root();
```
{% endraw %}

注意点: 根の変更には再構築が必要です。

</details>

<details class="api-operation" id="parent" markdown="1">
<summary><code>int hld.parent(v) const</code> — O(1)</summary>

`v` の親を返します。

{% raw %}
```cpp
int p = hld.parent(3);
```
{% endraw %}

注意点: `v` は `[0,N)`。根については根自身を返します。

</details>

<details class="api-operation" id="depth" markdown="1">
<summary><code>int hld.depth(v) const</code> — O(1)</summary>

根から `v` までの辺数を返します。

{% raw %}
```cpp
int d = hld.depth(3);
```
{% endraw %}

注意点: `v` は `[0,N)`。根の深さは0です。

</details>

<details class="api-operation" id="subtree-size" markdown="1">
<summary><code>int hld.subtree_size(v) const</code> — O(1)</summary>

`v` 自身を含む部分木の頂点数を返します。

{% raw %}
```cpp
int count = hld.subtree_size(1);
```
{% endraw %}

注意点: 部分木は構築時の根に依存します。

</details>

<details class="api-operation" id="head" markdown="1">
<summary><code>int hld.head(v) const</code> — O(1)</summary>

`v` が属するheavy pathの、根に最も近い頂点を返します。

{% raw %}
```cpp
int chain_head = hld.head(3);
```
{% endraw %}

注意点: heavy childが同サイズの場合の選択は隣接リスト順に依存します。

</details>

<details class="api-operation" id="in" markdown="1">
<summary><code>int hld.in(v) const</code> — O(1)</summary>

`v` のHLD配列上の位置を返します。

{% raw %}
```cpp
int position = hld.in(3);
```
{% endraw %}

注意点: 返り値は `[0,N)`。同じ位置を親から `v` への辺にも使います。

</details>

<details class="api-operation" id="out" markdown="1">
<summary><code>int hld.out(v) const</code> — O(1)</summary>

`v` の部分木区間 `[in(v),out(v))` の右端を返します。

{% raw %}
```cpp
int right = hld.out(1);
```
{% endraw %}

注意点: `out(v)` 自体は区間に含まれず、値域は `[1,N]` です。

</details>

<details class="api-operation" id="vertex-at" markdown="1">
<summary><code>int hld.vertex_at(position) const</code> — O(1)</summary>

HLD配列の `position` に置かれた頂点を返します。`in` の逆写像です。

{% raw %}
```cpp
int v = hld.vertex_at(hld.in(3));
```
{% endraw %}

注意点: `position` は `[0,N)` です。

</details>

<details class="api-operation" id="edge-index" markdown="1">
<summary><code>int hld.edge_index(u, v) const</code> — O(1)</summary>

隣接する `u,v` を結ぶ辺を、深い側の頂点の `in` に写します。

{% raw %}
```cpp
int position = hld.edge_index(1, 3);
```
{% endraw %}

注意点: `u,v` は木の辺の両端でなければなりません。根に対応する辺位置はありません。

</details>

<details class="api-operation" id="subtree-range" markdown="1">
<summary><code>pair&lt;int,int&gt; hld.subtree_range(v, edge = false) const</code> — O(1)</summary>

頂点部分木なら `[in(v),out(v))`、`edge=true` なら `v` の親辺を除いた `[in(v)+1,out(v))` を返します。

{% raw %}
```cpp
auto [left, right] = hld.subtree_range(1);
```
{% endraw %}

注意点: `edge=true` の葉では空区間になります。区間は常に半開区間です。

</details>

<details class="api-operation" id="is-ancestor" markdown="1">
<summary><code>bool hld.is_ancestor(a, v) const</code> — O(1)</summary>

`a` が `v` の祖先（自身を含む）なら `true` を返します。

{% raw %}
```cpp
bool contains = hld.is_ancestor(1, 3);
```
{% endraw %}

注意点: `a,v` は `[0,N)`。関係は構築時の根に依存します。

</details>

<details class="api-operation" id="lca" markdown="1">
<summary><code>int hld.lca(u, v) const</code> — O(log N)</summary>

heavy pathを上り、`u,v` のLCAを返します。

{% raw %}
```cpp
int ancestor = hld.lca(2, 3);
```
{% endraw %}

注意点: `u,v` は `[0,N)`。結果は構築時の根に依存します。

</details>

<details class="api-operation" id="kth-ancestor" markdown="1">
<summary><code>int hld.kth_ancestor(v, k) const</code> — O(log N)</summary>

`v` から親方向へ `k` 辺進んだ祖先を返します。

{% raw %}
```cpp
int parent = hld.kth_ancestor(3, 1);
```
{% endraw %}

注意点: `0<=k<=depth(v)`。`k==0` なら `v` です。

</details>

<details class="api-operation" id="kth" markdown="1">
<summary><code>int hld.kth(v, k) const</code> — O(log N)</summary>

`kth_ancestor(v, k)` の競技中向け短縮名です。

{% raw %}
```cpp
int parent = hld.kth(3, 1);
```
{% endraw %}

注意点: 引数の範囲と返り値は `kth_ancestor` と同じです。

</details>

<details class="api-operation" id="distance" markdown="1">
<summary><code>int hld.distance(u, v) const</code> — O(log N)</summary>

`u-v` 間の単純パスの辺数を返します。

{% raw %}
```cpp
int edges = hld.distance(2, 3);
```
{% endraw %}

注意点: 重み付き距離ではありません。最大値は `N-1` です。

</details>

<details class="api-operation" id="jump" markdown="1">
<summary><code>int hld.jump(u, v, k) const</code> — O(log N)</summary>

`u` から `v` への単純パス上で、`u` を0番目とする `k` 番目の頂点を返します。

{% raw %}
```cpp
int middle = hld.jump(2, 3, 2);
```
{% endraw %}

注意点: `0<=k<=distance(u,v)`。範囲外なら呼び出し側で判定してください。

</details>

<details class="api-operation" id="path-query" markdown="1">
<summary><code>hld.path_query(u, v, f, edge = false) const</code> — O(log N) callbacks</summary>

`u` から `v` へのパスを半開区間に分け、パス順に `f(left,right)` または
`f(left,right,reversed)` を呼びます。3引数版の `reversed=true` は `[left,right)` を右から左へ辿る区間です。
`edge=true` ではLCAの位置だけを除き、親辺を深い側の頂点位置で表します。
始点と終点が同じ鎖にあれば、両端の位置から向きと区間が直接決まります。異なる鎖をまたぐ場合は終点側の区間を一時保存し、逆順に取り出してパス順を保ちます。light edge を下るたびに部分木サイズが半分以下になるので、保存する区間数は int の値ビット数以内です。

{% raw %}
```cpp
hld.path_query(u, v, [&](int left, int right, bool reversed) {
  // reversedに応じて正順・逆順の区間積を取得する
});
```
{% endraw %}

注意点: 2引数callbackでは向きが渡らないため、可換な集約または範囲更新に使います。callbackの参照は呼び出し中だけ使用されます。

</details>

<details class="api-operation" id="vertex-path-query" markdown="1">
<summary><code>hld.vertex_query(u, v, f) const</code> — O(log N) callbacks</summary>

`path_query(u,v,f,false)` の明示的な頂点パス版で、両端とLCAを含みます。

{% raw %}
```cpp
hld.vertex_query(2, 3, [&](int left, int right) {
  answer += seg.prod(left, right);
});
```
{% endraw %}

注意点: 非可換な積では3引数callbackを使い、`reversed` に応じた区間積を用意してください。

</details>

<details class="library-notes" id="vertex-add-root-prefix" markdown="1">
<summary>実践例　頂点加算とパス和を Euler 順と LCA で各 O(log N) にする</summary>

[Library Checker の Vertex Add Path Sum](https://judge.yosupo.jp/problem/vertex_add_path_sum) では、頂点に値を加算し、両端を含むパス上の頂点の値を合計します。
`vertex_query` で O(log N) 個の区間を列挙して各区間の和を求めると、質問は最悪 O(log² N) です。
和なら、HLD の `in`、`out`、`lca` だけでも解けます。

1. `prefix(v)` を根から v までの両端を含む頂点和とします。頂点 p に x を加えると、`prefix` が x 増えるのは p の部分木だけです。
2. Euler 順の差分配列で `in(p)` に x、`out(p)` に −x を足します。初期値も同じ置き方でまとめてから Fenwick Tree を線形構築します。`out(p) == N` に備えて長さは N+1 とします。
3. `w = lca(u, v)` として、答えは `prefix(u) + prefix(v) - 2 * prefix(w) + a[w]` です。共通部分を引くと w も消えるので、**更新後の** `a[w]` を 1 回戻します。`u == v` でもこの式で求まります。根からの辺の和を使う場合は、この足し戻しは不要です。

構築と空間は O(N)、頂点加算と質問は各 O(log N) です。何本もの鎖をまたぐパスを繰り返し調べるときに向きます。根が端にある一本道では、どのパスも 1 区間です。また、1 回の加算で変更するのは通常の区間分解では 1 点、差分では 2 点です。一本道や更新中心の入力では区間分解が速いこともあります。共通部分を引けない最小値などには `vertex_query` を使います。

[比較スクリプト](https://github.com/blueberry1001/Blueberry-library/blob/main/benchmark/perf_20261212_tree_prefix.py) では、既存の verify、同じ Fenwick Tree で線形構築した区間分解、下の差分方式を同一入力で比較できます。

入力は `N Q`、頂点の初期値 N 個、無向辺 `u v` が N−1 行、操作が Q 行です。頂点番号は 0 始まりです。`0 p x` で頂点 p に x を加算し、`1 u v` でパス和を出力します。頂点数 N と操作数 Q が各 1 以上 50 万以下、初期値・加算値が 0 以上 10⁹ 以下なので、全頂点和は 10¹⁵ 以下で途中の計算も `long long` に収まります。

{% raw %}
```cpp
#include <iostream>
#include <vector>
#include "blueberry/data-structure/fenwick-tree.hpp"
#include "blueberry/graph/heavy-light-decomposition.hpp"
int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n, q;
  std::cin >> n >> q;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  std::vector<std::vector<int>> g(n);
  for (int i = 1; i < n; ++i) {
    int u, v;
    std::cin >> u >> v;
    g[u].push_back(v);
    g[v].push_back(u);
  }
  blueberry::HLD hld(g);
  std::vector<long long> diff(n + 1);
  for (int v = 0; v < n; ++v) {
    diff[hld.in(v)] += a[v];
    diff[hld.out(v)] -= a[v];
  }
  blueberry::FenwickTree<long long> bit(diff);
  auto prefix = [&](int v) { return bit.pref(hld.in(v) + 1); };
  while (q--) {
    int type;
    std::cin >> type;
    if (type == 0) {
      int v;
      long long x;
      std::cin >> v >> x;
      a[v] += x;
      bit.add(hld.in(v), x);
      bit.add(hld.out(v), -x);
    } else {
      int u, v;
      std::cin >> u >> v;
      int w = hld.lca(u, v);
      std::cout << prefix(u) + prefix(v) - 2 * prefix(w) + a[w] << '\n';
    }
  }
}
```
{% endraw %}

</details>

<details class="api-operation" id="edge-query" markdown="1">
<summary><code>hld.edge_query(u, v, f) const</code> — O(log N) callbacks</summary>

`path_query(u,v,f,true)` の辺パス版です。各辺は深い側の頂点の `in` で表します。

{% raw %}
```cpp
hld.edge_query(2, 3, [&](int left, int right) {
  answer += seg.prod(left, right);
});
```
{% endraw %}

注意点: `u==v` では空パスとなりcallbackを呼びません。非可換なら3引数callbackを使います。

</details>

<details class="library-notes" id="directed-edge-composition" markdown="1">
<summary>実践例　辺の向きで変わる関数合成と、Euler Tour ＋ LCA で足りる条件</summary>

### 根からの累積値で解けるか {#root-prefix}

木の形を固定し、`w = lca(u, v)` とします。ここでの Euler Tour は部分木を連続区間にする DFS の訪問順です。

- 辺の重みが両方向で同じなら、根からの辺の和 `D` でパス和は `D[u] + D[v] - 2 * D[w]` です。辺の重みが Δ 増えると、子側の頂点 `c` の部分木だけ `D` が Δ 増えます。Euler Tour の区間 `[in(c), out(c))` に加算するには、0 で初期化した長さ N+1 の Fenwick Tree で `in(c)` に Δ、`out(c)` に −Δ を加えます。初期値に `bit.sum(0, in(v)+1)` を足すと現在の `D[v]` になります。更新と一点取得は各 O(log N) です。HLD の `in` と `out` も使えます。
- 関数がすべて可逆で、現在の根からの累積値が分かる場合も打ち消しが使えます。根から v への合成を `F[v]`、v から根への合成を `G[v]` として、`G[u]`、`G[w]⁻¹`、`F[w]⁻¹`、`F[v]` の順に適用します。これで w と根の間の余分な移動が打ち消されます。特に各辺の往路と復路が互いの逆関数なら、LCA を使わずに `F[v](F[u]⁻¹(x))` で求まります。
- 下の例では両方向の関数を独立に決め、逆関数を持たない定数関数も許します。例えば `0 → 1` が常に 0 なら、`1 → 2` を `2x` から `3x` に変えても、根 0 から 1, 2 への合成はどちらも定数 0 のままです。根からの合成と LCA だけでは `1 → 2` の答えを復元できません。

### ACL segtree 1 本で両向きを持つ {#both-directions}

親から子を `down`、子から親を `up` として、入力時と更新時に関数の向きをそろえます。
`M::op(f, g)` は f を先に、g を後に適用します。隣り合う区間 L, R を下るときは L → R、上るときは R → L の順で合成します。

`edge_query` は始点から順に区間を返し、LCA の親辺を既に除いています。**長さ 1 の区間でも** `reversed` が真なら `up`、偽なら `down` を使います。同じ頂点への質問では関数を一度も適用せず、入力値がそのまま答えです。

頂点数 N、操作数 Q は 1 以上 200000 以下とします。頂点・辺番号は 0 始まりで、係数と x は 0 以上 998244353 未満です。計算は 998244353 を法とし、`ax+b` は `a != 0` のときに限り可逆です。構築と空間は O(N)、辺の更新は O(log N)、パスの質問は O(log² N) です。

- 初めに `N Q` と、入力順に N−1 本の辺 `u v a b c d` を読みます。u → v は `ax+b`、v → u は `cx+d` です。
- 続く Q 行の `0 i a b c d` は辺 i の両方向の関数を、初めの入力と同じ向きで置き換えます。
- `1 u v x` は u から v へ順に関数を適用した結果を出力します。

{% raw %}
```cpp
#include <iostream>
#include <utility>
#include <vector>
#include <atcoder/modint>
#include <atcoder/segtree>
#include "blueberry/algebra/monoids.hpp"
#include "blueberry/graph/heavy-light-decomposition.hpp"
using M = blueberry::monoid::AffineComposition<atcoder::modint998244353>;
struct Both { M::S down, up; };
Both join(Both l, Both r) { return {M::op(l.down, r.down), M::op(r.up, l.up)}; }
Both unit() { return {M::e(), M::e()}; }
Both read_pair() {
  int a, b, c, d;
  std::cin >> a >> b >> c >> d;
  return {{a, b}, {c, d}};
}
int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n, q;
  std::cin >> n >> q;
  struct Edge { int u, v; Both f; };
  std::vector<Edge> edges(n - 1);
  std::vector<std::vector<int>> g(n);
  for (auto& [u, v, f] : edges) {
    std::cin >> u >> v;
    f = read_pair();
    g[u].push_back(v);
    g[v].push_back(u);
  }
  blueberry::HLD hld(g);
  auto orient = [&](Edge e) {
    if (hld.parent(e.u) == e.v) std::swap(e.f.down, e.f.up);
    return e.f;
  };
  std::vector<Both> init(n, unit());
  for (auto e : edges) init[hld.edge_index(e.u, e.v)] = orient(e);
  atcoder::segtree<Both, join, unit> seg(init);
  while (q--) {
    int type;
    std::cin >> type;
    if (type == 0) {
      int i;
      std::cin >> i;
      auto& e = edges[i];
      e.f = read_pair();
      seg.set(hld.edge_index(e.u, e.v), orient(e));
    } else {
      int u, v, x;
      std::cin >> u >> v >> x;
      hld.edge_query(u, v, [&](int l, int r, bool reversed) {
        auto p = seg.prod(l, r);
        auto f = reversed ? p.up : p.down;
        x = (f.a * x + f.b).val();
      });
      std::cout << x << '\n';
    }
  }
}
```
{% endraw %}

入力例

{% raw %}
```text
4 9
0 1 0 0 1 0
2 1 1 3 2 0
1 3 3 1 4 5
1 0 2 1
1 1 2 1
1 2 3 1
1 3 2 1
1 2 2 7
0 1 1 3 3 0
1 0 2 1
1 1 2 1
1 3 2 1
```
{% endraw %}

出力例

{% raw %}
```text
0
2
13
18
7
0
3
27
```
{% endraw %}

更新前の `2 → 1 → 3` は `1 → 4 → 13`、反対方向の `3 → 1 → 2` は `1 → 9 → 18` です。辺 1 の更新で `1 → 2` が `3x` に変わり、最後の質問では `1 → 9 → 27` になります。

</details>

<details class="api-operation" id="single-vertex-query" markdown="1">
<summary><code>hld.vertex_query(v, f) const</code> — O(1) callback</summary>

1頂点を表す `[in(v),in(v)+1)` についてcallbackを1回呼びます。

{% raw %}
```cpp
hld.vertex_query(3, [&](int left, int right) {
  seg.apply(left, right, update);
});
```
{% endraw %}

注意点: 3引数callbackを渡した場合の `reversed` は `false` です。

</details>

<details class="api-operation" id="subtree-query" markdown="1">
<summary><code>hld.subtree_query(v, f, edge = false) const</code> — O(1) callback</summary>

`subtree_range(v,edge)` が空でなければ、その区間についてcallbackを1回呼びます。

{% raw %}
```cpp
hld.subtree_query(1, [&](int left, int right) {
  answer = seg.prod(left, right);
});
```
{% endraw %}

注意点: `edge=true` の葉ではcallbackを呼びません。3引数callbackの `reversed` は `false` です。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

API設計では [NyaanNyaan/library](https://github.com/NyaanNyaan/library) の頂点/辺query分離、
[ei1333/library](https://github.com/ei1333/library/blob/master/graph/tree/heavy-light-decomposition.hpp) の短い `la`・順序付き集約、
[sotanishy/cp-library-cpp](https://github.com/sotanishy/cp-library-cpp/blob/main/tree/hld.hpp) の非可換パス積を比較しました。
実装は入力グラフを書き換えず、深い木でも再帰DFSでスタックオーバーフローしない反復構築として独自に作成しています。

Library Checkerの `Vertex Add Path Sum`、`Vertex Add Subtree Sum`、`Vertex Set Path Composite`、
`Jump on Tree` で検証し、ランダム木では全操作を愚直解と比較しています。

</details>
