# 三角形列挙の再測定

比較対象は main `44daf967395dba1632ad1a25769c32746b4992ac` と [#107](https://github.com/blueberry1001/Blueberry-library/pull/107) の `5663c08c2f40fefdc0fd84a8bac3f0ec4881abe1`。公開ブランチを維持し、実装の追加変更を見送った。いずれも Xeon Platinum 8573C の共有VM、GCC 14.2.0・Clang 19.1.7、libstdc++、`-std=gnu++20 -O2 -DNDEBUG` で比較した。数値はペアごとのCPU時間の変化率の中央値 [第1, 第3四分位点]。負は短縮。

## 再現した条件

[前回のベンチ](../perf_20261212_graph_next.md)に使ったバイナリで CPU 2 に固定し、順序を交互に変えて12往復した。100頂点・1,274辺の列挙順ハッシュでは GCC で +38.3% [+21.7,+48.5]。一方、K520 は −0.8% [−2.1,+3.4] で、前回の +6.2% は安定しなかった。[生データ](repeat-gcc.csv) は元の40条件中の三角形10件を抽出したもの。

別の実験では、元のベンチの入力生成順を再現し、4つの実行ファイルの順番を均等に入れ替えて8試行した。CPU 1 に固定。生成と入出力は除外し、ウォームアップ1回、ハッシュは256回、個数と剰余積和は128回、完全グラフは1回のバッチ。全バイナリで各集計値が一致した。下表は元の main と比較した結果で、[生データ](multi.csv)の cpu と wall はバッチ全体のナノ秒。

| 集計と入力 | #107 | 辺の向きを pair 比較にした案 |
| --- | --- | --- |
| 100頂点、元の順序でハッシュ | +32.0% [+26.5,+37.7] | −0.8% [−5.5,+5.7] |
| 同じ辺を整列 | +19.3% [+15.4,+27.4] | −1.0% [−8.1,+2.3] |
| 同じ辺を再シャッフル | +23.7% [+21.4,+36.0] | −5.1% [−9.5,+6.9] |
| 別の乱数、100頂点 | +17.5% [+11.9,+22.0] | −3.6% [−10.4,−1.2] |
| 元の入力で個数 | −15.7% [−18.1,−11.7] | −3.5% [−6.3,−2.3] |
| 元の入力で剰余積和 | −64.5% [−65.7,−61.0] | −18.9% [−21.2,−13.4] |
| K520、ハッシュ | +0.6% [−5.3,+2.3] | −0.6% [−5.5,+3.3] |

## 採用判断

`pair` 比較はハッシュの回帰をほぼ解消したが、個数と剰余積和の両方で #107 の利点を減らした。次数に頂点IDの比較結果を足す案（`sgn`）も個数集計で +0.2% まで戻った。集計内容とコンパイラが生成するコードに敏感で、一律の改善を確認できなかった。

走査の添字だけを unsigned にして不一致なら continue する試作（`uintS`）も調べた。**この比較だけは #107 が基準**。元のベンチでの100頂点ハッシュは [GCC](repro-g++-uintS.csv) で −27.6%、[Clang](repro-clang++-uintS.csv) で −6.2%。しかし Library Checker `enumerate_triangles` の公式 verify ドライバで起動・入出力込み36往復を行うと、最大完全グラフは [GCC](lc-36-g++.csv) で +3.2% [+0.03,+9.15]、[Clang](lc-36-clang++.csv) で +0.3% [−3.85,+4.88]。公式乱数 `max_random_00` はそれぞれ −1.7%、−0.8%。使用配列は同じで、メモリの差はない。ハッシュを使わない実際の処理では利得が安定しないため見送った。

## 再現

このブランチのルートで実行する。LC は `yosupo06/library-checker-problems` の `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3`。問題を生成し、ACL を `.deps/ac-library` に用意する。公式ドライバでは CPU 2 固定、各4ケースで実行順を交替し、全回で公式出力と比較する。時刻の単位はマイクロ秒。

```sh
d=$(mktemp -d)
p=benchmark/perf_20261212_graph_tri
taskset -c 1 python3 "$p/recheck.py" callbacks >"$d/multi.csv"
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry/graph | tar -xC "$d"
for c in g++ clang++; do
  taskset -c 2 python3 "$p/recheck.py" lc "$c" "$LC/graph/enumerate_triangles" >"$d/lc-$c.csv"
done
for v in base head uintS; do
  inc="$d"
  if [ "$v" = head ]; then inc=.; fi
  if [ "$v" = uintS ]; then inc="$d/uintS"; python3 "$p/recheck.py" candidate "$inc"; fi
  g++ -std=gnu++20 -O2 -DNDEBUG -I"$inc" -I. benchmark/perf_20261212_graph_next.cpp -o "$d/tri-$v"
done
taskset -c 2 python3 benchmark/perf_20261212_graph_next.py "$d/tri-base" "$d/tri-head" >"$d/repeat.csv"
taskset -c 2 python3 benchmark/perf_20261212_graph_next.py "$d/tri-head" "$d/tri-uintS" >"$d/unsigned.csv"
```

`uintS` の元のベンチを再計測するなら、[recheck.py](recheck.py) で生成する `uintS.hpp` を一時 include ディレクトリの `blueberry/graph/triangle-enumeration.hpp` とし、`-I.` の前にそのディレクトリを置く。基準は #107。この文書の異なる測定の中央値は合算しない。
