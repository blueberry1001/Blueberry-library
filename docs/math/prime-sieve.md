---
title: Prime Sieve
documentation_of: //blueberry/math/prime-sieve.hpp
---

[カテゴリへ戻る]({{ '/categories/math.html' | relative_url }}) · [共通ガイド]({{ '/guide.html' | relative_url }})

## 概要

Eratosthenesの篩で、上限以下の素数を前計算します。

上限をNとして構築O(N log log N)、メモリO(N)です。素数判定・指定した値以下の素数の個数・上限取得・素数一覧の参照取得はO(1)です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`PrimeSieve`](#construct) | O(N log log N) |
| [`sieve.is_prime`](#is-prime) | O(1) |
| [`sieve.prime_count`](#prime-count) | O(1) |
| [`sieve.primes`](#primes) | O(1) access |
| [`sieve.limit`](#limit) | O(1) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- 素数の個数をPとして、一覧の列挙は構築時に完了しています。取得時には参照を返します。
- 判定表は `[0, N]` の全値を64ビット単位で保持します。512個ごとにそれより小さい素数の個数を整数1個で記録し、素数一覧には別途整数をP個保持します。
- 初期値は2・3・5・7の倍数を除く周期パターンです。1を除き、2・3・5・7を戻して、末尾の余分なビットを消します。残りの素数pについては、p以上かつ6で割った余りが1または5の整数だけを掛けます。これで `p²` 以降にある未処理の合成数を消せます。
- 1区間を `2^20` 個に分け、区間内で最初の倍数を求めてから `6p` 間隔で消します。32ビットの上限では区間幅が `sqrt(N)` より大きいため、区間ごとの素数候補の走査は全体でO(N)に収まります。各語に残ったビットを数えて一覧の容量を確保し、下位ビットから順に取り出します。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include "blueberry/math/prime-sieve.hpp"
int main() {
  blueberry::PrimeSieve sieve(10);
  assert(sieve.is_prime(7));
  assert(!sieve.is_prime(9));
  assert(sieve.prime_count(7) == 4);
  assert(sieve.prime_count(10) - sieve.prime_count(4) == 2);
  assert(sieve.primes().size() == 4);
  assert(sieve.limit() == 10);
}
```
{% endraw %}

<details class="api-operation" id="construct" markdown="1">
<summary><code>PrimeSieve sieve(limit)</code> — O(N log log N)</summary>

`0..limit` の素数判定表と素数一覧を構築します。

{% raw %}
```cpp
blueberry::PrimeSieve sieve(1'000'000);
```
{% endraw %}

注意点: `limit` は0以上。大きな上限では判定表・個数表・素数一覧のメモリが必要です。上限が0または1のとき、一覧は空です。

</details>

<details class="api-operation" id="is-prime" markdown="1">
<summary><code>bool sieve.is_prime(x) const</code> — O(1)</summary>

`x` が素数かどうかを返します。

{% raw %}
```cpp
if (sieve.is_prime(97)) { /* prime */ }
```
{% endraw %}

注意点: `x` は `[0,limit]`。範囲外はassertで停止します。

</details>

<details class="api-operation" id="prime-count" markdown="1">
<summary><code>int sieve.prime_count(int x) const</code> — O(1)</summary>

`x` 以下の素数の個数を返します。512個ごとの累積個数に、残りの最大8語の `popcount` を加えます。

{% raw %}
```cpp
int a = sieve.prime_count(10);                         // 2, 3, 5, 7 の4個
int b = sieve.prime_count(10) - sieve.prime_count(4);  // [5,10] の2個
```
{% endraw %}

注意点: `0 <= x <= limit` が前提です。0と1では0を返します。閉区間 `[l,r]` の個数は `l > 0` なら `prime_count(r) - prime_count(l-1)`、`l == 0` なら `prime_count(r)` です。

</details>

<details class="api-operation" id="primes" markdown="1">
<summary><code>const vector&lt;int&gt;&amp; sieve.primes() const</code> — O(1) access</summary>

昇順の素数一覧へのconst参照を返します。

{% raw %}
```cpp
for (int p : sieve.primes()) { /* use p */ }
```
{% endraw %}

注意点: 参照先は `sieve` の生存中だけ有効です。返り値のvectorは変更できません。`sieve` への代入時には一覧の内容が変わり、要素への参照やイテレータが無効になる場合があります。

</details>

<details class="api-operation" id="limit" markdown="1">
<summary><code>int sieve.limit() const</code> — O(1)</summary>

判定表の上限 $N$ を返します。

{% raw %}
```cpp
int n = sieve.limit();
```
{% endraw %}

注意点: コンストラクタ引数と同じ値で、構築後は変化しません。

</details>
