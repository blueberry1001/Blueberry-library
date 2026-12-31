---
title: Min-Cost Flow (Network Simplex / Radix Heap)
documentation_of: //blueberry/graph/min-cost-flow.hpp
---

[カテゴリへ戻る]({{ '/categories/graph.html' | relative_url }})

## 概要

有向グラフの最小費用流（`flow` / `slope`）および流量上下限・負辺・頂点需給付き最小費用 b-フロー（`b_flow`）を解きます。`flow` と `b_flow` は preorder thread 木と block search pricing を用いる Network Simplex 法、`slope` と小流量の `flow` は Radix Heap と 0 縮小費用 DAG 上の Dinic 多経路増加を組み合わせた Primal-Dual 法を使います。

N は頂点数、M は辺数、F は流量です。Network Simplex 法は実測で非常に高速ですが最悪指数時間になり得ます。`slope` は非負費用（または負費用時に初回 SPFA でポテンシャル初期化後）に各増加フェーズを高速化し、最悪では F に依存します。メモリは O(N + M) です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`MinCostFlow<Cap,Cost,CostSum> mcf(n)`](#construct) | O(N) |
| [`mcf.size() → int`](#size) | O(1) |
| [`mcf.add_edge(u,v,cap,cost) → int`](#add-edge) | 償却 O(1) |
| [`mcf.add_edge(u,v,lower,upper,cost) → int`](#add-edge-bounds) | 償却 O(1) |
| [`mcf.add_supply(v,amount)`](#add-supply) | O(1) |
| [`mcf.add_demand(v,amount)`](#add-demand) | O(1) |
| [`mcf.get_edge(i) → Edge`](#get-edge) | O(1) |
| [`mcf.edges() → vector<Edge>`](#edges) | O(M) |
| [`mcf.b_flow() → optional<CostSum>`](#b-flow) | 実測高速（最悪指数 O(2^M)） |
| [`mcf.flow(s,t[,limit]) → pair<Cap,CostSum>`](#flow) | 実測高速（最悪指数 O(2^M)） |
| [`mcf.slope(s,t[,limit]) → vector<pair<Cap,CostSum>>`](#slope) | O(N+M) / フェーズ等 |
| [`mcf.potential(v) → CostSum`](#potential) | O(1) |

<details class="extra-operations" markdown="1">
<summary>その他の操作・型</summary>

| 操作 | 計算量 |
| --- | --- |
| [`MinCostFlow() / copy / move / ~MinCostFlow`](#special) | O(1) / O(N+M) |
| [`mcf.potentials() → vector<CostSum>`](#potentials) | O(N) |
| [`MinCostFlow::Edge`](#edge-struct) | 公開構造体 |

</details>

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- テンプレート引数は `MinCostFlow<Cap = long long, Cost = long long, CostSum = Cost>` です。`Cap` / `Cost` / `CostSum` は整数型（`__int128_t` も `CostSum` に指定可）を想定します。
- 頂点番号は `0 <= u, v < N`、辺の容量は `lower <= upper`（2 引数容量版では `cap >= 0`）が必要です。自己ループと `lower == upper` の固定辺も扱えます。
- `b_flow()` は負辺・負閉路・負の `lower`/`upper`・非連結成分を扱います。`add_supply` / `add_demand` の総和が 0 でない場合や実行不能な場合は `std::nullopt` を返します。
- `b_flow()` の最小コストや中間演算が `long long` を超え得る場合（Library Checker `min_cost_b_flow` 等）は `CostSum = __int128_t` を指定してください。内部では GCC/Clang の `__int128_t` が使える環境では安全範囲判定のもと `int64_t` でピボットを回し、範囲外時のみ `__int128_t` へフォールバックします。
- `flow(s, t, limit)` と `slope(s, t, limit)` は `s != t` かつ `s` から到達可能な負閉路がないことを前提とします。既定の `limit` は `numeric_limits<Cap>::max()` です。前回の `flow()` / `slope()` 後の残余グラフに対する追加呼び出しにも対応します。`slope()` は深さ最大 `N` の再帰 DFS を使います。
- `b_flow()` が実行不能で `std::nullopt` を返した場合、各辺の `flow` は下限 `lower` に書き換えられている可能性があります。
- `potential(v)` / `potentials()` は直前の `b_flow()` が成功した後のみ有効で、`flow()` / `slope()` では更新されません。非連結成分の双対変数には `±(1 + N * max|cost|)` 程度のオフセットが含まれる場合があります。
- `flow()` は `limit <= 8` のとき Radix Heap + Dinic の `slope()` 経路を使い、それ以外は残余グラフ上の Network Simplex 経路（バイパス辺 `s -> t` のコスト `M = 1 + N * max_abs_cost`、ダミー辺 `x -> t` のコスト `2M`）を使います。
- 比較対象は ACL の `atcoder::mcf_graph` です。ACL は非負辺かつ単一経路 Dijkstra ですが、本実装は負辺・下限流量・b-フローに対応し、大容量・密グラフ・同コスト多経路で高速化を狙った設計です。
- 実測（WSL GCC 13.3.0 `-O2 -DNDEBUG`, 1コア）: ACL `atcoder::mcf_graph` 比較の solve 時間は `sparse_cap1e7` `3.57 → 1.51 ms`（2.37x）、`sparse_unit` `1.71 → 1.12 ms`（1.52x）、`bipartite_300` `32.68 → 14.98 ms`（2.18x）、`bipartite_500` `142.75 → 65.51 ms`（2.18x）、小流量の `grid_50x50` `2.05 → 3.24 ms`、`slope_lim200` `0.82 → 0.92 ms`。公式 `min_cost_b_flow` 全54ケースで AC（最大ケース wall 13 ms）。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include "blueberry/graph/min-cost-flow.hpp"
int main() {
  blueberry::MinCostFlow<long long, long long> mcf(4);
  mcf.add_edge(0, 1, 2, 1);
  mcf.add_edge(0, 2, 1, 2);
  mcf.add_edge(1, 2, 1, 1);
  mcf.add_edge(1, 3, 1, 3);
  mcf.add_edge(2, 3, 2, 1);
  auto [f, c] = mcf.flow(0, 3);
  assert(f == 3 && c == 10);
  blueberry::MinCostFlow<long long, long long, __int128_t> bf(3);
  bf.add_supply(0, 2);
  bf.add_demand(2, 2);
  bf.add_edge(0, 1, 1, 2, -3);
  bf.add_edge(1, 2, 0, 2, 1);
  assert(bf.b_flow().value() == -4);
}
```
{% endraw %}

<details class="api-operation" id="construct" markdown="1">
<summary><code>MinCostFlow(int n)</code> — O(N)</summary>

`n` 頂点・0 辺のグラフを構築します。`n >= 0`。

{% raw %}
```cpp
blueberry::MinCostFlow<long long, long long> mcf(5);
```
{% endraw %}

注意点: `n == 0` も有効です（`b_flow()` は 0 または自己ループ和、`flow` は空グラフでは呼べません）。

</details>

<details class="api-operation" id="size" markdown="1">
<summary><code>int mcf.size() const</code> — O(1)</summary>

頂点数 `N` を返します。

{% raw %}
```cpp
assert(mcf.size() == 4);
```
{% endraw %}

注意点: 構築後は変化しません。

</details>

<details class="api-operation" id="add-edge" markdown="1">
<summary><code>int mcf.add_edge(int from, int to, Cap cap, Cost cost)</code> — 償却 O(1)</summary>

流量下限 0、上限 `cap`、費用 `cost` の有向辺を追加し、辺 ID（0-indexed）を返します。

{% raw %}
```cpp
int id = mcf.add_edge(0, 1, 3, -2);
(void)id;
```
{% endraw %}

注意点: `0 <= from, to < N`, `cap >= 0`。負の `cost` も指定できますが、`flow` / `slope` では `s` から到達可能な負閉路がない前提です。

</details>

<details class="api-operation" id="add-edge-bounds" markdown="1">
<summary><code>int mcf.add_edge(int from, int to, Cap lower, Cap upper, Cost cost)</code> — 償却 O(1)</summary>

流量範囲 `[lower, upper]`、費用 `cost` の有向辺を追加し、辺 ID を返します。

{% raw %}
```cpp
int id = mcf.add_edge(0, 1, 1, 5, 3);
(void)id;
```
{% endraw %}

注意点: `lower <= upper`。負の下限・上限も `b_flow()` で扱えます。

</details>

<details class="api-operation" id="add-supply" markdown="1">
<summary><code>void mcf.add_supply(int v, Cap amount)</code> — O(1)</summary>

頂点 `v` の供給量 `b[v]` に `amount` を加算します。

{% raw %}
```cpp
mcf.add_supply(0, 4);
```
{% endraw %}

注意点: 負の `amount` は需要として加算されます。

</details>

<details class="api-operation" id="add-demand" markdown="1">
<summary><code>void mcf.add_demand(int v, Cap amount)</code> — O(1)</summary>

頂点 `v` の供給量 `b[v]` から `amount` を減算します。

{% raw %}
```cpp
mcf.add_demand(3, 4);
```
{% endraw %}

注意点: `add_supply(v, -amount)` と同等です。

</details>

<details class="api-operation" id="get-edge" markdown="1">
<summary><code>Edge mcf.get_edge(int i) const</code> — O(1)</summary>

辺 ID `i` の現在の状態（`from, to, lower, cap, flow, cost`）を値で返します。

{% raw %}
```cpp
auto e = mcf.get_edge(0);
(void)e;
```
{% endraw %}

注意点: `0 <= i < M`。`cap` は上限流量 `upper` です。

</details>

<details class="api-operation" id="edges" markdown="1">
<summary><code>std::vector&lt;Edge&gt; mcf.edges() const</code> — O(M)</summary>

全辺の現在の状態を値配列で返します。

{% raw %}
```cpp
auto es = mcf.edges();
(void)es;
```
{% endraw %}

注意点: 内部配列への参照は返しません。

</details>

<details class="api-operation" id="b-flow" markdown="1">
<summary><code>std::optional&lt;CostSum&gt; mcf.b_flow()</code> — 実測高速（最悪指数 O(2^M)）</summary>

容量制約 `lower <= flow <= upper` とフロー整合性 `out - in == b[v]` を満たす最小費用流を求め、最適なら総費用、実行不能なら `std::nullopt` を返します。

{% raw %}
```cpp
blueberry::MinCostFlow<long long, long long, __int128_t> bf(2);
bf.add_edge(0, 1, 1, 2, 3); bf.add_supply(0, 1); bf.add_demand(1, 1);
assert(bf.b_flow().value() == 3);
```
{% endraw %}

注意点: 実行後は `get_edge` / `potential` で流量と双対変数を取得できます。自己ループは負費用なら `upper`、非負なら `lower` に固定します。負閉路が容量有限なら適切に飽和させます。

</details>

<details class="api-operation" id="flow" markdown="1">
<summary><code>std::pair&lt;Cap, CostSum&gt; mcf.flow(int s, int t[, Cap flow_limit])</code> — 実測高速（最悪指数 O(2^M)）</summary>

`s` から `t` へ最大 `flow_limit`（省略時は `Cap` の最大値）まで流した `{追加流量, 追加費用}` を返します。

{% raw %}
```cpp
auto [f, c] = mcf.flow(0, 3, 2);
(void)f; (void)c;
```
{% endraw %}

注意点: `s != t`、`flow_limit <= 0` は `{0, 0}`。`flow()` 後の残余グラフで追加の `flow()` / `slope()` を呼べます。自己ループは変更しません。

</details>

<details class="api-operation" id="slope" markdown="1">
<summary><code>std::vector&lt;std::pair&lt;Cap, CostSum&gt;&gt; mcf.slope(int s, int t[, Cap flow_limit])</code> — O(N+M) / フェーズ等</summary>

`s` から `t` への流量と最小費用の折れ線点列（先頭 `{0, 0}`、傾きが同一の中間点を統合）を返します。

{% raw %}
```cpp
auto pts = mcf.slope(0, 3);
(void)pts;
```
{% endraw %}

注意点: `s != t`。`s` から到達可能な負閉路がない前提です。負費用辺が残余に存在する場合は初回に SPFA でポテンシャルを初期化します。

</details>

<details class="api-operation" id="potential" markdown="1">
<summary><code>CostSum mcf.potential(int v) const</code> — O(1)</summary>

直前の `b_flow()` 成功後の頂点 `v` の双対変数 `p[v]` を返します。

{% raw %}
```cpp
auto p0 = bf.potential(0);
(void)p0;
```
{% endraw %}

注意点: `b_flow()` が成功した後でのみ呼び出してください。相補性条件は `flow > lower => cost + p[from] - p[to] <= 0`、`flow < upper => cost + p[from] - p[to] >= 0` です。

</details>

<details class="api-operation" id="potentials" markdown="1">
<summary><code>std::vector&lt;CostSum&gt; mcf.potentials() const</code> — O(N)</summary>

直前の `b_flow()` 成功後の全頂点の双対変数配列を返します。

{% raw %}
```cpp
auto ps = bf.potentials();
(void)ps;
```
{% endraw %}

注意点: `b_flow()` 成功後に呼び出してください。

</details>

<details class="api-operation" id="special" markdown="1">
<summary><code>MinCostFlow() / copy / move / ~MinCostFlow</code> — O(1) / O(N+M)</summary>

既定構築は空グラフ。コピー・ムーブは標準 `vector` に従い所有します。

{% raw %}
```cpp
blueberry::MinCostFlow<long long, long long> empty;
auto copy = empty;
(void)copy;
```
{% endraw %}

注意点: ムーブ元への操作は破棄または再代入のみ行ってください。

</details>

<details class="api-operation" id="edge-struct" markdown="1">
<summary><code>struct Edge { int from, to; Cap lower, cap, flow; Cost cost; }</code> — O(1)</summary>

`get_edge` と `edges` が返す辺情報構造体です。

{% raw %}
```cpp
blueberry::MinCostFlow<long long, long long>::Edge e{0, 1, 0, 5, 0, 2};
(void)e;
```
{% endraw %}

注意点: `cap` は上限流量（`upper`）を保持します。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

- LEMON `NetworkSimplex` の preorder thread 木・block search pricing・Cunningham の強実行可能基底を参考に独立実装しました。
- Library Checker `min_cost_b_flow` の上位提出（`#51941`・`#194239`）のアルゴリズム構成を調査しました。コードは転載していません。
- 公式検証: [Min Cost b-flow](https://judge.yosupo.jp/problem/min_cost_b_flow)（`verify/graph/min-cost-b-flow.test.cpp`）。
- `tests/random/min-cost-flow.cpp`: `atcoder::mcf_graph` との `flow` / `slope` 差分検証、および `b_flow` の実行可能性・相補性条件・自己ループ・負辺・負閉路・128bit 費用の検証。

</details>
