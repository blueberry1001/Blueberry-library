# Matrix::inv の比較

44daf96 と 059e628 を同一 Linux x86-64 ゲスト (AMD EPYC 9V74) で比較した。ACL 864245a、Library Checker Problems 6a94d97 を用いた。各入力につき両版とも最初の1回を除外し、以降も起動順を交互に入れ替えた。各行に中央値、最小、最大、全試行の順で記録した。

- gcc / clang は CPU 2 固定の5回、末尾が -repeat のファイルは CPU 0 固定の7回。コンパイラは GCC 14.2 と Clang 19.1.7。生成・全要素のハッシュ計算を除いた calls 件合計を測った。初回の CPU 2 での計測中は CPU 0 で make test も実行した。
- official / official-repeat はどちらも GCC で5回。試行番号ごとに26件の wall_ms の和を取った中央値 [最小, 最大] は CPU 2 で 2783 [2760, 2858] → 1775 [1756, 1781] ms、CPU 0 で 2783 [2720, 2855] → 1770 [1735, 1810] ms。プロセス起動・入出力を含み、公式 checker は計時外。ピーク RSS の各入力の中央値の最大はどちらも 5504 → 3584 KiB。
- cycle-gcc / cycle-clang は行交換が連続する小さい重み付き循環置換に絞った追加試験。CPU 0、19回。GCC の次数17～32では中央値で3～7%の後退があり、Clang ではこの範囲で11～15%短縮。通常の密行列や混合入力とは異なる傾向がある。
- pilot-gcc / pilot-clang だけは base が 059e628、head は最初の行交換時に swaps.reserve(n - 1) を加えた試作。上の cycle と同じ条件で比較した。両コンパイラで安定して回帰を解消する結果にはならず不採用。

BASE は変更前のツリー、ACL は atcoder/ を含むディレクトリ、LC は generate.py があるディレクトリを指定する。変更後のルートから次を実行する。

```sh
python3 "$LC/generate.py" -p inverse_matrix
for cpu in 2 0; do
  runs=5
  if [ "$cpu" = 0 ]; then runs=7; fi
  for cc in g++ clang++-19; do
    taskset -c "$cpu" python3 benchmark/perf_20261212_matrix.py "$BASE" . "$ACL" --compiler "$cc" --runs "$runs"
  done
  taskset -c "$cpu" python3 benchmark/perf_20261212_matrix.py "$BASE" . "$ACL" --official-root "$LC"
done
for cc in g++ clang++-19; do
  PYTHONPATH=benchmark taskset -c 0 python3 -c 'import perf_20261212_matrix as p; p.cases=lambda:((n,n,"weighted_cycle",524288//(n*n)) for n in [8,12,15,16,17,20,24,32]); p.main()' "$BASE" . "$ACL" --compiler "$cc" --runs 19
done
```
