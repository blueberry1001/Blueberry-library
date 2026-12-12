# Z配列・最長共通部分文字列・部分列数の測定

実装の比較範囲は `44daf967395dba1632ad1a25769c32746b4992ac`（base）から
`972eb632f7f57710420313f97f62caf5a555d694`（head）まで。計測用コードとCSVは次のコミットで追加した。
既存の文字列高速化PR #100とは別のヘッダを対象にしており、この比較には同PRの変更を含めていない。

Linux x86-64、AMD EPYC 9V74、GCC 14.2.0、Clang 19.1.7、libstdc++、
ACL `864245a00b00dd008d1abfdc239618fdb7d139da`。両版とも `-std=gnu++20 -O2 -DNDEBUG`。
CPU 2に固定して各1回暖機し、交互に先行順を変えて各12回。時間は `steady_clock` で測った。
下表は中央値（ms）。CSVには全試行、最小値、中央値、最大値、呼び出し数、チェックサムを収録。
全196条件で両版のチェックサムが一致し、172条件で中央値が短縮した。
共有環境で外れ値があり、僅差や短時間の測定にはぶれがある。

| 入力 | GCC base → head | Clang base → head |
| --- | ---: | ---: |
| Z配列、26種類一様、50万 | 1.187 → 0.925 | 1.284 → 0.910 |
| Z配列、2文字交互、50万 | 0.768 → 0.478 | 0.601 → 0.419 |
| 最長共通部分文字列、26種類一様、各15万 | 22.327 → 20.680 | 22.651 → 20.781 |
| 最長共通部分文字列、26種類一様、各50万 | 82.528 → 77.501 | 80.606 → 76.402 |
| 部分列数、整数 [0, N) 一様、50万 | 44.434 → 1.988 | 45.606 → 1.665 |
| 部分列数、順列、50万 | 42.709 → 1.647 | 47.276 → 1.341 |

## 入力と解釈

乱数は `std::mt19937`、seed 20261212。各行はCSVの `calls` 回の合計時間で、入力生成と入出力を除く。

- [Z配列 GCC](z-gcc.csv) / [Clang](z-clang.csv)。長さ32・4096・500000。26種類、二値、
  二値95%偏り、全同一、周期7、長さN/8の周期、先頭文字が再出現しない列、周期3、交互、4種類、全バイト。
  戻り値の全要素を計測後に照合した。先頭不一致の読み飛ばしだけでは交互列で遅くなったため、
  末尾まで一致した場合は周期に基づいて確定済みの範囲を倍々に広げる。Clangの50万・95%偏りは+6.5%。
- [最長共通部分文字列 GCC](lcs-gcc.csv) / [Clang](lcs-clang.csv)。片側32・4096・150000・500000。
  26種類、二値、全バイト、95%偏り、周期7のずれ、共通文字なし、末尾1文字違い、後半が一致する短い文字列。
  50万では26種類と全バイトを測った。接尾辞配列の構築を含め、返す4座標を計測後に照合した。
  片側32の周期列でClangは+2.7%。短い方が接尾辞のケースは両版とも早期終了し、差はごく小さい。
- [部分列数 GCC](count-gcc.csv) / [Clang](count-clang.csv)。長さ256・4096・500000の整数列、
  `atcoder::modint998244353`。順列・昇順・負値・INT_MIN近傍・偏り・全同一・32種類・広域・外れ値など。
  返り値の整数を1回ごとにハッシュへ加える時間を含む。直接表は最大N要素で、今回の型では最大4Nバイト。
  `rare` は0とN−1の交互列の末尾から2番目だけがN。先行サンプルで除外できず、全体走査後にソートに戻る。
  GCCで256要素が+15.9%（128回合計0.212 → 0.246 ms）、50万が+5.0%（8.690 → 9.128 ms）。

## 再現

リポジトリルートのBashから、上記ACLを `.deps/ac-library` に置いて実行する。
CPU番号とClangのコマンド名は環境に合わせる。ローカルにACLの別コピーがある場合も
同じACLを参照するよう、ライブラリ側は `-iquote`、ACL側は `-isystem` とした。

```bash
set -eu
d=$(mktemp -d)
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry/string | tar -x -C "$d"
for cc in g++ clang++-19; do
  for name in z lcs count; do
    src="benchmark/perf_20261212_str_more_$name.cpp"
    flags=(-std=gnu++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wshadow -isystem .deps/ac-library)
    "$cc" "${flags[@]}" -iquote "$d" "$src" -o "$d/base"
    "$cc" "${flags[@]}" -iquote . "$src" -o "$d/head"
    for i in {0..12}; do
      order="base head"
      if (( i % 2 == 0 )); then order="head base"; fi
      for v in $order; do taskset -c 2 "$d/$v" > "$d/$cc-$name-$v-$i.csv"; done
    done
  done
done
echo "$d"
```

生出力は操作、N、分布、呼び出し回数、チェックサム、合計msの順。
最初の5列の一致を確認し、0回目を除いた12回の最終列から集計する。

## 差分テスト

専用の [check.cpp](check.cpp) はZ配列を二値長18・三値長11以下の全列と周期境界で愚直解と比較する。
部分列数では符号付き・符号なし整数の上下限付近と表の幅の境界を確認する。
既存のランダムテストには最長共通部分文字列の全探索比較も含まれる。

```bash
g++ -std=gnu++20 -O1 -g -I. -I.deps/ac-library -D_GLIBCXX_ASSERTIONS \
  -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie \
  benchmark/results/perf_20261212_str_more/check.cpp -o "$d/check"
"$d/check"
CPPFLAGS=-I.deps/ac-library python3 scripts/check_cpp.py random \
  tests/random/{count_subsequences,longest-common-substring-fast,sequence-batch-four}.cpp
```
