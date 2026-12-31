# Combinations の前計算と問い合わせ

比較対象は 44daf96 と 295da25。Linux x86-64 の AMD EPYC 9V74 ゲスト、GCC 14.2、Clang 19.1.7、ACL 864245a、Library Checker Problems 6a94d97。主計測は Python から base と head を交互に起動し、各版1回ずつの準備実行を除外した。全試行で結果を比較した。計測値が小さい場合、数パーセントの差でも実際の時間差は小さい。

## 同じ入力での再実行

変更後ツリーのルートから実行する。BASE は変更前のツリー、ACL は atcoder/ の親、LC は generate.py があるディレクトリ。Linux の CPU 番号とコンパイラ名は実行環境に合わせる。

```sh
python3 "$LC/generate.py" -p binomial_coefficient_prime_mod
runner=benchmark/perf_20261212_combinations.py
taskset -c 2 python3 "$runner" "$BASE" . "$ACL" --official-root "$LC" --runs 5
for cc in g++ clang++-19; do
  taskset -c 2 python3 "$runner" "$BASE" . "$ACL" --compiler "$cc" --runs 7
  taskset -c 0 python3 "$runner" "$BASE" . "$ACL" --compiler "$cc" --grid --runs 9
done
```

- CSV は各行に中央値、最小、最大、全試行を順に収録。時間は ms、ピーク RSS は KiB。共通して GNU++20、-O2、-pipe、-Wall、-Wextra、-Wshadow。主計測の -final は CPU 2、初回と -repeat は CPU 0。初回と合成入力の -repeat は他のコアでの検証と一部重なった。公式の -repeat と -final、合成入力の -final は他のローカルビルドの終了後に実行した。
- official は既存の verify ドライバを -D_GLIBCXX_ASSERTIONS でコンパイルする。ハッシュ照合済みの入力20件に対して、毎回公式 checker と出力の SHA-256 の両方で照合。wall_ms は起動・入出力込み、checker は計時外。合計値は各試行番号について20件の和を作ってから中央値を取る。lo と hi は各ファイルで問い合わせた n の最大値。法 2 と 3 のように極小の表で100万件を処理する場合、大半は入出力と問い合わせの時間となる。
- gcc / clang は -DNDEBUG で42条件。seed は 20261212。lo～hi の一様な上限を持つ tables 個の表を構築し、表を順番に巡りながら queries 回の問い合わせを行う。入力生成と表の全要素のハッシュは計時外。valid は有効な C、permutation は有効な P、boundary は k=0 または n、uniform は n と k を独立に選んで範囲外も含む。998244353 と 1000000007 は固定法、その他は動的な法。各試行の build と query を分けた。問い合わせコードに変更はなく、ばらつきもあるため問い合わせの高速化は主張しない。
- grid は [ABC042 D](https://atcoder.jp/contests/abc042/tasks/arc058_b) の公開例4件。各版で縦横2～15の全11,025通りを通常の格子 DP と照合してから、例ごとに calls 回の表構築・経路計算・期待値照合・ハッシュ更新・表の破棄の合計を測る。AtCoder への提出はしていない。

## 独立した型別の試験

fields.csv は CPU 2 固定で 1 回準備後、交互に 7 回。各行は1構築あたりの CPU 時間を ns で示す。表の破棄、端の階乗・逆階乗の取得、指定件数の C と P の問い合わせとハッシュ更新を含む。下のプログラムは各条件の合計 CPU 時間と実時間を ms で出力する。CHECK_QUADRATIC を加えた場合は整数倍と係数同士の乗算が異なる二次拡大体を使う。fields-repeat.csv は Clang の二次拡大体を同じバイナリで16回追加測定したもの。例えば法 2^61−1 の次数1～256の混合では 2168 → 2182 ns とほぼ同等で、重い係数型に一律の改善は期待できない。

```sh
for cc in g++ clang++-19; do
  for flag in '' -DCHECK_QUADRATIC; do
    for rev in base head; do
      root="$BASE"
      if [ "$rev" = head ]; then root=.; fi
      "$cc" -std=gnu++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wshadow -I"$root" -isystem "$ACL" $flag benchmark/perf_20261212_combinations_fields.cpp -o "/tmp/comb-$rev"
      "/tmp/comb-$rev" exhaustive >"/tmp/comb-$rev.out"
    done
    cmp /tmp/comb-base.out /tmp/comb-head.out
    for i in 0 1 2 3 4 5 6 7; do
      order="head base"
      if [ $((i % 2)) = 1 ]; then order="base head"; fi
      for rev in $order; do taskset -c 2 "/tmp/comb-$rev"; done
    done
  done
done
```

## 再測定と回帰

- 公式20件の合計実時間の中央値 [最小, 最大] は -final で 2039.64 [1985.47, 2057.39] → 1823.52 [1702.83, 1843.13] ms、-repeat で 1993.19 [1950.31, 2058.20] → 1738.08 [1706.96, 1797.22] ms。入力別ピーク RSS 中央値の最大はともに 87,684 KiB。初回は並行ビルドで実時間のばらつきが大きかった。
- official-short はいずれかの再測定で遅くなった入力を15回ずつ追加確認した。med_random_01 の 50.27 → 54.43 ms の増加は、追加試行の 52.92 → 52.34 ms では再現しなかった。4件とも追加試行の中央値の差は約1%以内で、安定した短縮とは判断しない。
- gcc-short では、極小の表を21回ずつ追加確認した。法 2、N=1 で8192表の構築が 0.550 → 0.564 ms、固定法 998244353、N=2～8 で16384表が 3.343 → 3.423 ms。ごく小さい表は同等か数 ns/表の悪化もある。問い合わせは法 2 で -final の 6.909 → 8.293 ms の増加が、追加試行では 7.070 → 6.924 ms となった。
- 初期案は一時オブジェクトと整数の乗算を要求し、一部の独自型でコンパイルできなかった。採用版は必要な演算を使えない場合に従来の構築を維持する。専用の左辺値の回帰試験を加えた。

```sh
PYTHONPATH=benchmark taskset -c 2 python3 -c 'import perf_20261212_combinations as p; all_cases=p.fixtures; p.fixtures=lambda d:(r for r in all_cases(d) if r[-1] in ("example_00","med_random_01","mod3_00","small_random_02")); p.main()' "$BASE" . "$ACL" --official-root "$LC" --runs 15
PYTHONPATH=benchmark taskset -c 2 python3 -c 'import perf_20261212_combinations as p; all_cases=p.cases; p.cases=lambda:(r for r in all_cases() if r[1] <= 8); p.main()' "$BASE" . "$ACL" --runs 21
```
