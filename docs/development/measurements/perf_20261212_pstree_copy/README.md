# PersistentSegmentTree のコピー初期化の互換性

[PR #123](https://github.com/blueberry1001/Blueberry-library/pull/123) の `d9d932d55e2a7e161d88b510ea6c364526b7ba8d` に対する修正。比較元の main は `44daf967395dba1632ad1a25769c32746b4992ac`、修正ヘッダとテストは `f7277a951f8c2ab3ff16f1caf151ec995349d665`。

## 再現条件

旧版は区間積の再帰から格納値を `return` するので、コピー初期化を使う。#123 の左右の境界を合成する際に、部分木全体の値を直接 `T(...)` で初期化する2か所がある。ここだけは明示的なコンストラクタも候補に入る。

`test.cpp` の値型には、削除した `explicit Value(const Value&)` と、使用できる `Value(const volatile Value&)` がある。直接初期化はより適合する前者を選ぶ。main では成功し、#123 では `prefix` と `suffix` の両方でコンパイルエラーになった。修正では private 関数の戻り値でコピー初期化し、演算の両引数が従来どおり一時値となるようにした。単に格納値を参照で渡すと、左辺値・右辺値が混ざる呼び出しを禁止した演算を壊す。

- GCC 14.2.0、Clang 19.1.7 の GNU++20 と GNU++23 で3版を比較。配列から構築した0～33要素の9サイズで空区間を含む全区間を確認した。最大値を参照で返す演算では長さ8から set・apply で更新し、過去版の prod と get を確認した。
- 追加テスト、#123 の非可換演算テスト、既存の乱択テストは各処理系・規格で10シード、Clang GNU++23 の ASan・UBSan で5シード通過。単独・重複 include と #123 の例の oj-bundle、該当ドキュメントの例も確認した。
- 影響範囲のローカル公式チェッカーは区間関数合成16件、長方形和14件、全ヘッダ9件を通過。オンライン提出はしていない。
- 既存の値を保つコピー、結合的な演算、両側単位元の前提は同じ。#123 が省いた単位元との演算の回数や、演算・コピーの副作用までは再現しない。更新処理で利用できる型を一般に拡張する変更は含まない。

## 全体時間

[元の計測](../perf_20261212_pstree/README.md) と同じ公式入力9件、同じドライバを使う。Debian 13、共有 Xeon Platinum 8573C、CPU 2 固定、`-std=gnu++20 -O2 -DNDEBUG`。起動・入出力・構築・全操作・終了を含む CPU 時間を wait4 で取得。各入力で両版を1回ずつ予熱し、先後を交互にして6組を比較。公式 hash.json と入力、毎回の出力の SHA-256 を照合した。コンパイルと照合は計測外。各反復番号の合計の中央値 [最小–最大]、単位 ms。組ごとに独立した比較で、別の組の数値は直接比較しない。

| 基準 | 処理系 | 基準の時間 | 修正版 | 増減 | 短縮 |
| --- | --- | ---: | ---: | ---: | ---: |
| main | GCC | 3900.060 [3841.844–4183.064] | 3070.5755 [2984.901–3228.480] | −21.27% | 6/6 |
| main | Clang | 3433.042 [3359.023–3713.747] | 2937.9205 [2886.428–3096.842] | −14.42% | 6/6 |
| #123 | GCC | 3185.540 [3096.066–3584.731] | 3312.866 [3131.455–3475.162] | +4.00% | 3/6 |
| #123 | Clang | 2960.4095 [2823.770–3282.842] | 2923.727 [2794.319–3155.054] | −1.24% | 5/6 |
| #123 追試 | GCC | 3548.278 [3339.641–3721.166] | 3488.0925 [3318.975–3799.649] | −1.70% | 7/10 |

main 比では長方形和が GCC 25.79%、Clang 18.86%、区間関数合成が GCC 9.56%、Clang 6.28% 短縮した。#123 比で大きな変化があったのは GCC の区間関数合成。初回は 1022.933 → 1127.967 ms（+10.27%、短縮1/6）。別コアで行っていた検証の終了後に同じ CPU で再度予熱し、10組測ると 1071.6175 → 1040.557 ms（−2.90%、短縮8/10）だった。初回の max_random_00 は +12.06%、追試は −1.85%。共有環境のばらつきがあり、回帰の方向は再現しなかった。

#123 と修正版の実行ファイルを比較すると、GCC の区間関数合成だけ機械語に違いがあり、長方形和および Clang の両方はバイト一致した。一致した Clang の区間関数合成でも6組の中央値は −6.75% 変動した。修正単体での速度向上は主張しない。

## 再現手順

リポジトリ直下で実行する。Library Checker problems は `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3`、ACL は `864245a00b00dd008d1abfdc239618fdb7d139da` を使用。CPU 番号は環境に合わせる。CSV の version 列の main は各ファイル名に示した比較元を指す。既存の CSV を再集計するには、report.py.txt に渡す CSV のパスを `$w` から `$d` に置き換える。

```sh
set -eu
base=44daf967395dba1632ad1a25769c32746b4992ac
pr=d9d932d55e2a7e161d88b510ea6c364526b7ba8d
prev=docs/development/measurements/perf_20261212_pstree
d=${prev}_copy
w=$(mktemp -d)
mkdir "$w/main" "$w/pr123"
git archive "$base" blueberry | tar -x -C "$w/main"
git archive "$pr" blueberry | tar -x -C "$w/pr123"
export CPPFLAGS="-I.deps/ac-library"
for c in g++ clang++
do
  for std in gnu++20 gnu++23
  do
    for inc in "$w/main" .
    do
      "$c" -std="$std" -O2 -I"$inc" "$d/test.cpp" -o "$w/test"
      "$w/test" 20261212
    done
    if "$c" -std="$std" -O2 -I"$w/pr123" "$d/test.cpp" -o "$w/old" 2>"$w/diag"
    then
      echo "unexpected success for #123"
      exit 1
    fi
    grep 'error:.*deleted' "$w/diag"
    python3 scripts/check_cpp.py random --compiler "$c" --standard "$std" --jobs 1 --random-runs 10 --random-timeout 30 "$d/test.cpp" "$prev/test.cpp" tests/random/data-structure-expansion.cpp
  done
done
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" python3 scripts/check_cpp.py random --compiler clang++ --standard gnu++23 --jobs 1 --random-runs 5 --random-timeout 30 "$d/test.cpp" "$prev/test.cpp" tests/random/data-structure-expansion.cpp
python3 scripts/plan_verification.py --event-name pull_request --base "$pr" --head HEAD --output "$w/plan.json"
make verify VERIFY_REPEATS=1 VERIFY_PATHS="--output .verification/copy --plan $w/plan.json"

problems=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
for p in rectangle_sum point_set_range_composite
do
  python3 "$problems/generate.py" "$problems/data_structure/$p/info.toml"
done
for c in g++ clang++
do
  for b in pr123 main
  do
    taskset -c 2 python3 "$prev/official.py.txt" "$c" "$w/$b" 6 "$problems" > "$w/$b-$c.csv"
    python3 "$prev/report.py.txt" "$w/$b-$c.csv" 6
  done
done
taskset -c 2 python3 "$prev/official.py.txt" g++ "$w/pr123" 10 "$problems" > "$w/recheck-g++.csv"
python3 "$prev/report.py.txt" "$w/recheck-g++.csv" 10
```
