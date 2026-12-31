---
title: Binary Trie
documentation_of: //blueberry/data-structure/binary-trie.hpp
---

[カテゴリへ戻る]({{ '/categories/data-structure.html' | relative_url }})

## 概要

固定bit長の符号なし整数の多重集合です。`BinaryTrie<UInt, Bits>` は重複込みの順位・k番目・最小XORを扱います。値と問合せ値は `[0, 2^Bits)`。`xor_min(x)` は格納要素ではなく **min(x xor a[i])の値** を返します。

Nは重複を含む要素数、Dmaxは過去最大の異なる値の数、L=ceil(Bits/4)、Hはclear以降のpool slot数の最大値です。問合せは最悪O(L)、insert/eraseは償却O(L)、単発最悪O(H+L)。メモリはO(1+H)=O(1+Dmax)です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`BinaryTrie<UInt,`](#construct) | O(1) |
| [`tree.size`](#size) | O(1) |
| [`tree.empty`](#empty) | O(1) |
| [`tree.insert`](#insert) | 償却 O(L) |
| [`tree.erase`](#erase) | 償却 O(L) |
| [`tree.count`](#count) | O(L) |
| [`tree.rank`](#rank) | O(L) |
| [`tree.kth`](#kth) | O(L) |
| [`tree.xor_min`](#xor-min) | O(L) |
| [`tree.clear`](#clear) | O(H) |

<details class="extra-operations" markdown="1">
<summary>その他の操作・型</summary>

| 操作 | 計算量 |
| --- | --- |
| [`BinaryTrie`（コピー構築）](#copy-construct) | O(H) |
| [`operator=`（コピー代入）](#copy-assign) | O(H + Hdst) |
| [`BinaryTrie`（移動構築）](#move-construct) | O(1) |
| [`operator=`（移動代入）](#move-assign) | O(Hdst) |
| [`~BinaryTrie`](#destruct) | O(H) |

</details>

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- ACLに対応する構造はありません。既定のUIntはuint32_t、BitsはUIntの値bit数です。UIntはbool以外の符号なし整数型で、`1 <= Bits <= UIntの値bit数` が必要です。
- `N <= INT_MAX`、ノード数 `<= INT_MAX` が必要です。ノードプール添字と個数をintで持ちます。
- 内部表現は 4bit（16分木）の経路圧縮 Radix Trie です。葉を親スロット内に直接埋め込み、要素数 0・1 種類ではノード確保を行いません。`xor_min` は 16bit マスクの XOR 置換（`perm16`）と `std::countr_zero` を用い、`rank` / `kth` の 16 要素走査は実行 CPU が AVX2 対応かつ `BLUEBERRY_EXTRA_FAST_FORCE_SCALAR` 未定義時に AVX2 命令へディスパッチします。
- Bitsが型の全幅と等しくても、幅と同じbit数のshiftは行いません。
- 削除は 1 パスで行い、子が 1 つだけ残った内部ノードは自動縮約して再利用プールへ戻します。重複挿入は新しいノードを作りません。clearは容量も解放します。free-listの拡張によりeraseでも再確保が起こり得ます。
- size/emptyはO(1)。eraseは同じ値を1個だけ削除し、存在しなければfalseです。
- 所有権はvector内で完結し、コピーは独立、移動元は空で再利用可能です。返り値は所有値で内部参照を公開しません。
- 再帰はなく、eraseの一時経路はO(L)。allocation例外後の強い例外保証は提供しません。範囲違反は呼び出し側が守る前提条件です。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <cstdint>
#include "blueberry/data-structure/binary-trie.hpp"
int main() {
  blueberry::BinaryTrie<std::uint64_t> tree;
  tree.insert(2); tree.insert(7); tree.insert(7);
  assert(tree.count(7) == 2);
  assert(tree.rank(7) == 1);
  assert(tree.kth(2).value() == 7);
  assert(tree.xor_min(6).value() == 1); // 6 xor 7
  assert(tree.erase(7) && tree.count(7) == 1);
  assert(!tree.erase(9));
  tree.clear();
  assert(!tree.kth(0) && !tree.xor_min(0));
}
```
{% endraw %}

<details class="api-operation" id="construct" markdown="1">
<summary><code>BinaryTrie&lt;UInt, Bits&gt;()</code> — O(1)</summary>

空の多重集合を作ります。ノード領域は最初の挿入時に確保します。

{% raw %}
```cpp
blueberry::BinaryTrie<unsigned, 30> tree;
```
{% endraw %}

注意点: テンプレート引数と値の範囲は概要を参照。

</details>

<details class="api-operation" id="copy-construct" markdown="1">
<summary><code>BinaryTrie(const BinaryTrie&amp; other)</code> — O(H)</summary>

格納値・集約を独立に複製します。以降の更新は相互に影響しません。

{% raw %}
```cpp
auto copy = tree;
```
{% endraw %}

注意点: 各ノードの保持情報もコピーします。コピー元は変更しません。

</details>

<details class="api-operation" id="copy-assign" markdown="1">
<summary><code>BinaryTrie&amp; operator=(const BinaryTrie&amp; other)</code> — O(H + Hdst)</summary>

既存内容を破棄して独立コピーに置き換え、自身への参照を返します。

{% raw %}
```cpp
auto copy = tree;
copy = tree;
```
{% endraw %}

注意点: 自己代入も可能。Hdstは代入前の宛先のpool slot数です。

</details>

<details class="api-operation" id="move-construct" markdown="1">
<summary><code>BinaryTrie(BinaryTrie&amp;&amp; other)</code> — O(1)</summary>

格納領域の所有権を移動します。移動元は空となり再利用できます。

{% raw %}
```cpp
auto moved = std::move(tree);
```
{% endraw %}

注意点: 内部参照は公開しません。std::moveには<utility>をincludeします。

</details>

<details class="api-operation" id="move-assign" markdown="1">
<summary><code>BinaryTrie&amp; operator=(BinaryTrie&amp;&amp; other)</code> — O(Hdst)</summary>

宛先の内容を破棄して所有権を移動し、自身への参照を返します。移動元は空です。

{% raw %}
```cpp
auto moved = tree;
moved = std::move(tree);
```
{% endraw %}

注意点: 自己move代入は何もしません。Hdstは代入前の宛先のpool slot数です。

</details>

<details class="api-operation" id="destruct" markdown="1">
<summary><code>~BinaryTrie()</code> — O(H)</summary>

所有する値と領域をすべて破棄します。

{% raw %}
```cpp
{ auto copy = tree; } // スコープ末尾で破棄
```
{% endraw %}

注意点: 通常は明示呼出ししません。共有所有権や外部バッファへの依存はありません。

</details>

<details class="api-operation" id="size" markdown="1">
<summary><code>int tree.size() const</code> — O(1)</summary>

重複を含む要素数を返します。

{% raw %}
```cpp
assert(tree.size() >= 0);
```
{% endraw %}

注意点: int上限を超える挿入は禁止。

</details>

<details class="api-operation" id="empty" markdown="1">
<summary><code>bool tree.empty() const</code> — O(1)</summary>

要素数が0ならtrueです。

{% raw %}
```cpp
if (tree.empty()) assert(tree.size() == 0);
```
{% endraw %}

注意点: 移動元も空になります。

</details>

<details class="api-operation" id="insert" markdown="1">
<summary><code>void tree.insert(UInt x)</code> — 償却 O(L)</summary>

xを1個挿入します。同じ値も重複して数えます。

{% raw %}
```cpp
tree.insert(7); tree.insert(7);
```
{% endraw %}

注意点: Nとノード数はINT_MAX以下。単発最悪O(H+L)。

</details>

<details class="api-operation" id="erase" markdown="1">
<summary><code>bool tree.erase(UInt x)</code> — 償却 O(L)</summary>

xを1個削除できればtrue、存在しなければfalseです。

{% raw %}
```cpp
bool removed = tree.erase(7);
(void)removed;
```
{% endraw %}

注意点: 最後の1個が消えると不要なノードを縮約して再利用候補に戻します。単発最悪O(H+L)。

</details>

<details class="api-operation" id="count" markdown="1">
<summary><code>int tree.count(UInt x) const</code> — O(L)</summary>

xと等しい要素の個数を返します。

{% raw %}
```cpp
auto copies = tree.count(7);
(void)copies;
```
{% endraw %}

注意点: 空集合なら0。

</details>

<details class="api-operation" id="rank" markdown="1">
<summary><code>int tree.rank(UInt x) const</code> — O(L)</summary>

xより小さい値の個数を重複込みで返します。

{% raw %}
```cpp
assert(tree.rank(0) == 0);
```
{% endraw %}

注意点: x自体の重複数は含みません。

</details>

<details class="api-operation" id="kth" markdown="1">
<summary><code>optional&lt;UInt&gt; tree.kth(int k) const</code> — O(L)</summary>

昇順で0-indexのk番目を返します。

{% raw %}
```cpp
assert(!tree.kth(-1));
```
{% endraw %}

注意点: k<0またはk>=Nならnullopt。重複もそれぞれ1要素と数えます。

</details>

<details class="api-operation" id="xor-min" markdown="1">
<summary><code>optional&lt;UInt&gt; tree.xor_min(UInt x) const</code> — O(L)</summary>

xとのXORが最小となるXOR値を返します。

{% raw %}
```cpp
if (!tree.empty()) { auto distance = tree.xor_min(0).value(); (void)distance; }
```
{% endraw %}

注意点: 空ならnullopt。相手の要素が必要ならx xor 返り値で復元できます。

</details>

<details class="api-operation" id="clear" markdown="1">
<summary><code>void tree.clear()</code> — O(H)</summary>

全要素と保持容量を解放し、空にします。

{% raw %}
```cpp
tree.clear(); assert(tree.empty());
```
{% endraw %}

注意点: 以前の最大ノード数Hに依存します。その後も挿入できます。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

- [公式Set Xor Min](https://judge.yosupo.jp/problem/set_xor_min)ではcountで重複挿入を抑えて集合として使います。
- 重複・rank/kth・64 bitの最上位・1 bit型・削除slot再利用は独立sorted-vector oracleで検証します。
- [公開上位提出403013](https://judge.yosupo.jp/submission/403013)のbitmap階層を用いた集合と比較し、こちらは固定bit経路で多重集合と順位を扱う設計です。
- 公開ソースは転記していません。

</details>
