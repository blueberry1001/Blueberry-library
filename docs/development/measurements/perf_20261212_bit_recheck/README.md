# Fenwick Tree の集中更新と照会の追試（2026-12-12）

[#108](https://github.com/blueberry1001/Blueberry-library/pull/108) はドラフトのまま、8b039bc83191c7c1300d83fb0f076e0650647ea3 で固定した。このブランチは再現用の記録だけを追加する。
比較先の [#98](https://github.com/blueberry1001/Blueberry-library/pull/98) は 4dd25880187ce9ec63ba2deb84b53f9376a3ce65、開始時の main は 44daf967395dba1632ad1a25769c32746b4992ac。

## 追試条件

Xeon Platinum 8573C 共有 VM、GCC 14.2 と Clang 19.1.7、`-std=gnu++20 -O2 -DNDEBUG`。long long、N=31、4096、65536、200003、1000003、Q=40万。
各サイズで一様加算、先頭16点、両端2点、先頭1点、両端から各16点、99%を先頭16点、prefix、加算と区間和の混合、区間和、長さ最大32の区間和、構築の11条件。初期値は 0～31、増分は −15～15。構築は floor(4Q/N)+1 回繰り返して各回1回の prefix を含む。
各版を別プロセスで1回暖機、版数ごとにシャッフルし先頭を巡回。プロセス CPU 時間を std::clock で測り、生成・検査は除いた。各組で全要素 get と戻り値から作ったハッシュを照合し全件一致。

- CPU 2 固定で [GCC](summary-g++.csv) と [Clang](summary-clang++.csv) 各12回、seed 27001～27012。`main`、`pr98`、#98 の add だけ1始まりに戻した `restore`、#108 の `head` を比較した。
- CPU 1 固定で [GCC](final-g++.csv) と [Clang](final-clang++.csv) 各15回、seed 29001～29015。`pr98`、`head`、#108 の最初の4096要素だけ補正を省く [未採用の実験版](experiment.patch.txt) `candidate` を比較した。
- CSV の時刻は ms。samples_ms は全回の実測値、checksums は同じ入力で各版共通なので head の行に記録した。別 CPU で検証と測定が同時に進んだ時間帯がある。特に CPU 1 は同一条件で2倍程度の変動があり、未変更の操作も動く。時刻の中央値に加えて、同じ seed の時間比を取ってから中央値を計算した。

## N=1000003 の #98 と #108

CPU 2 の中央値（ms）と、同じ seed での #108 / #98 の比の中央値。比が1より小さければ #108 が短い。

| 操作 | GCC #98 → #108 | 比 | Clang #98 → #108 | 比 |
|---|---|---:|---|---:|
| 一様加算 | 16.397 → 9.955 | 0.619 | 16.645 → 9.865 | 0.592 |
| 先頭16点 | 9.951 → 7.822 | 0.835 | 11.174 → 7.851 | 0.711 |
| 両端2点 | 4.799 → 5.182 | 1.098 | 4.758 → 5.099 | 1.096 |
| 両端から各16点 | 7.015 → 6.612 | 0.965 | 8.144 → 6.608 | 0.842 |
| prefix | 8.512 → 6.970 | 0.840 | 8.799 → 7.262 | 0.867 |
| 区間和 | 17.113 → 14.393 | 0.862 | 16.260 → 13.234 | 0.816 |
| 混合 | 17.562 → 12.833 | 0.752 | 15.066 → 12.515 | 0.852 |
| 構築 | 7.238 → 7.460 | 0.955 | 8.015 → 7.437 | 0.926 |

両端2点の更新は CPU 2 の12組中 GCC 11組、Clang 9組で #108 が遅い。CPU 1 でも両コンパイラで15組中14組が遅く、同じ seed での時間比の中央値は GCC 1.139、Clang 1.192。両端の範囲を広げると差は小さくなり、向きも変わる。構築の GCC は CPU 2 で時刻の中央値と比の中央値で向きが異なり、安定した改善とは判断しない。

CPU 1 の実験版では #108 に対し、N=1000003 の先頭1点で時間比が GCC 0.787、Clang 0.883、両端2点では 0.968、0.912 に下がった。ただし両端から各16点で 1.037、1.070、N=31 の一様加算で 1.081、1.048 と逆方向の条件もある。最初のブロックを特別扱いして処理が増え、do-while のため契約外の index == n も無操作から範囲外アクセスに変わる。実験版は採用せず #108 を維持した。

## 再現

リポジトリ直下から実行する。CPU 番号は環境に合わせる。実験版パッチは一時ディレクトリだけに適用する。

```sh
set -eu
d="$PWD/docs/development/measurements/perf_20261212_bit_recheck"
w=$(mktemp -d)
mkdir "$w/main" "$w/pr98" "$w/pr108"
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry | tar -x -C "$w/main"
git archive 4dd25880187ce9ec63ba2deb84b53f9376a3ce65 blueberry | tar -x -C "$w/pr98"
git archive 8b039bc83191c7c1300d83fb0f076e0650647ea3 blueberry | tar -x -C "$w/pr108"
cd "$w"
cp -r pr108 candidate
patch -p1 -d candidate < "$d/experiment.patch.txt"
for c in g++ clang++; do
  taskset -c 2 python3 "$d/run.py.txt" "$c" main pr98 12 400000 > "$c.csv"
  taskset -c 1 python3 "$d/run.py.txt" "$c" main pr98 15 400000 -DRECHECK > "alternate-$c.csv"
  python3 "$d/summary.py.txt" "$c.csv" > "summary-$c.csv"
  python3 "$d/summary.py.txt" "alternate-$c.csv" > "final-$c.csv"
  python3 "$d/compare.py.txt" "summary-$c.csv"
  python3 "$d/compare.py.txt" "final-$c.csv"
done
```
