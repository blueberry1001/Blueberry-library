# 文字列の計測（2026-12-12）

対象は `44daf967395dba1632ad1a25769c32746b4992ac`（base）と `82c7aa7`（head、テスト追加まで）。
Linux x86-64、AMD EPYC 9V74、GCC 14.2.0 / Clang 19.1.7、libstdc++、`-std=gnu++20 -O2 -DNDEBUG`。
CPU 2 に固定し、同じベンチから2本のバイナリを作り、実行順を交互に入れ替えた。
共有環境で別コアのビルドも動いていたため、外れ値を含む。以下は時間の中央値で、単位は ms。

## 差分テスト

計測前にリポジトリのルートから次のコマンドを実行する。既定では seed 1〜20 を使用する。
KMP の異なる型の列・末尾の一致を愚直解と比較し、Aho–Corasick で全バイト値、
実辺の分岐、構築前にコピーした辞書の独立性、重複登録、空文字列の集計を確認する。

```bash
python3 scripts/check_cpp.py random benchmark/results/perf_20261212_str/check.cpp
```

## API 単体

各1回暖機後11回。CSV には最小・中央値・最大・全試行を記録した。
[通常の文字列処理 (GCC)](gcc.csv) / [同 (Clang)](clang.csv) /
[Aho–Corasick (GCC)](aho-gcc.csv) / [同 (Clang)](aho-clang.csv)。
時刻取得は `steady_clock`、入力生成・入出力は計測外。全試行で base と head のチェックサムが一致した。

| 操作・入力 | GCC base → head | Clang base → head |
| --- | ---: | ---: |
| Manacher 英小文字50万 | 3.655 → 2.668 | 3.347 → 2.932 |
| Manacher 2文字種50万 | 7.799 → 5.871 | 7.599 → 5.731 |
| 接頭辞関数 英小文字50万 | 1.181 → 0.731 | 1.731 → 0.877 |
| KMP 英小文字50万、長さ62500の部分列を探索 | 0.543 → 0.473 | 1.482 → 1.322 |
| KMP 先頭文字なし50万 | 0.295 → 0.119 | 1.260 → 0.119 |
| Eertree 集計 50万字周期7、3回分 | 19.976 → 11.989 | 19.254 → 15.422 |
| Aho–Corasick 英小文字12000語×32字、予約なし、登録から集計まで | 103.121 → 58.843 | 87.266 → 59.651 |

- `perf_20261212_str.cpp` は seed 20261212、長さ32・4096・500000。
  英小文字一様、二値一様、二値95%偏り、全同一、周期7、深い後退を起こす入力。
  Manacher・接頭辞関数・KMP は `calls` 件の合計で、結果ベクトルの破棄とハッシュは計測外。
  KMP は前処理を含み、通常は本文中央から長さ N/8 を切り出す。先頭文字なし・全文一致・本文より長い場合も計測。
  長すぎる場合の head は時計の分解能に近く、比率の解釈には向かない。
- Eertree は先頭入力から事前に作った木の `count()` のみ。形状の末尾に異なる回文数 D を付記。
  1回分の全出力を事前に照合し、計測中は `max(1, 1500000 / D)` 回の各出力から1要素を集計、破棄も含める。
- `perf_20261212_str_aho.cpp` は seed 1729、形状は分布・文字種数・語数・語長・予約有無。n は root 込みノード数。
  登録（コンストラクタ込み）、構築、本文の集計とその合計を同じ辞書で計測。本文は小120字、中2万字、他20万字。
  `total` は各試行の合計の中央値。ID、親、link、集計を照合。

## トレードオフ

- Manacher は両コンパイラの全18条件で短縮。鏡像と上限が異なる両側で比較を省き、偶奇2走査と出力以外 O(1) を保った。
- GCC の二値4096字の接頭辞関数は +4.3%、Clang の50万字の深い後退を伴う KMP は +4.6%。
  一律に検索ループを置き換える案は入力による回帰があり、通常の後退処理を残した。
- Eertree の追加処理変更は採らず、集計の逆走査に絞った。Clang の32字同一列では
  46875回の合計が2.162 → 3.663（約46 → 78 ns/回）、50万字の95%偏りでも +2.0%。
  大きな木の走査削減が効く一方、短い鎖の依存関係は残る。
- Aho–Corasick は全10条件で登録から集計までの合計が短縮。二値の登録だけでは GCC +14.3%、Clang +14.5%。
  構築後の幅優先順の配列は4Vバイトから8(V−1)バイトに増える（この環境の要素サイズで計算、余剰容量を除く）。
  この配列により集計時にノードを再参照せずに済む。予約なしのピークメモリはノード再確保のタイミングにも依存する。

## 再現

リポジトリルート、Bash。CPU 番号と Clang の実行ファイル名は環境に合わせる。

```bash
set -eu
d=$(mktemp -d)
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry/string | tar -x -C "$d"
for cc in g++ clang++-19; do
  for source in benchmark/perf_20261212_str{,_aho}.cpp; do
    "$cc" -std=gnu++20 -O2 -DNDEBUG -I"$d" "$source" -o "$d/base"
    "$cc" -std=gnu++20 -O2 -DNDEBUG -I. "$source" -o "$d/head"
    for i in {0..11}; do
      order="base head"
      if (( i % 2 == 0 )); then order="head base"; fi
      for v in $order; do
        taskset -c 2 "$d/$v" > "$d/$cc-${source##*/}-$v-$i.csv"
      done
    done
  done
done
echo "$d"
```

生出力は操作、n、形状、呼出数、チェックサム、合計ms の順。各行で最初の5項の一致を確認し、
0回目を除く1〜11回目の最終列を集計する。

## 公式入力と既存の入出力プログラム

[公式入力の再測定](official.csv) と [先行測定](overlap.csv) を分離した。
先行測定はサニタイザテストと一部重なり、Manacher の全同一で67.31 → 70.43と逆転した。
再測定では同じ入力で39.37 → 38.99、最大ランダムで35.80 → 34.42。出力が大きく実行全体の差は小さい。
Aho–Corasick は再測定で random_03 が300.76 → 171.09、bfs_02 が74.48 → 61.82。
almost_single_00 のピーク RSS 中央値は117440 → 118940 KiB、random_03 は116540 → 104108 KiB。

Library Checker の問題リポジトリ `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3` を使う。
`string/{aho_corasick,enumerate_palindromes}/info.toml` を指定して `python3 generate.py <info.toml> --compile-checker` で生成。
上の GCC コマンドで source を `verify/string/{aho-corasick,enumerate-palindromes}.test.cpp` の各ファイルに替え、
各問題の `in/<case>.in` を標準入力、通常ファイルを標準出力とし、同じ実行順で1回暖機＋7回。
CPU 2に固定した Python から `subprocess.Popen` 前〜`os.wait4` 後の `time.monotonic_ns()` 差を計測し、
起動・入出力・終了を含めた。RSS は `ru_maxrss` で親プロセスの影響も受ける。
初回出力を公式 checker で確認し、全出力の SHA-256 が同じことを確認した。
