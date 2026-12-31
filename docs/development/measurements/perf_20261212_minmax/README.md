# DoubleEndedPriorityQueue の両端削除と構築

対象は [Library Checker の Double-Ended Priority Queue](https://judge.yosupo.jp/problem/double_ended_priority_queue)。初期値と追加値に重複があり、挿入と両端の1個削除だけを行う。N と Q は最大 50 万ずつ。既存の `verify/data-structure/double-ended-priority-queue.test.cpp` は入力を順に読み、初期配列から min-max heap を構築する。

基準は main `44daf967395dba1632ad1a25769c32746b4992ac`、変更した実装は `a7ae7d712a59cde081e25aeeb0d1692b53474448`。公開 API、比較器、型要件、計算量、連続領域を使う設計は同じ。ACL にこの両端優先度キューの標準実装はない。

## どの解法を選ぶか

| 条件 | 実装と費用 |
| --- | --- |
| 現在の両端だけをオンラインで使う | 本クラスは線形構築、参照 O(1)、削除は最悪 O(log(N+1))、追加は償却 O(log(N+1))。N はその時点の個数。保持容量は同時に必要だった個数に応じる。 |
| 後から任意の値を削除、下限検索 | multiset.cpp は初期値を整列して `std::multiset` を構築。端はイテレータで1個だけ消す。両端以外も使うときは追加の機能が役立つ。 |
| 標準ヒープで両端を使う | two-heaps.cpp は昇順と降順の `std::priority_queue` を構築。片側で削除した ID を他方で遅延削除する。先頭に削除済み要素が多数残ると1操作に集中し、保持量は挿入総数に依存する。 |
| 全追加値が事前に分かる | fastset.cpp は初期値と挿入を位置付きでまとめて整列し、圧縮後の各値の個数を保持。正の個数を持つ位置だけを FastSet に入れ、両端を next と prev で探す。前処理は読み込んだ値の数 K に対し O(K log(K+1))。操作列も保持する。 |
| 最小または最大の片側だけ | 通常の `std::priority_queue` で十分。全入力への解にならないので比較表には含めない。 |

## 公式入力の計測

Debian 13、共有 Xeon Platinum 8573C、CPU 2 固定。GCC 14.2.0、Clang 19.1.7 で `-std=gnu++20 -O2 -DNDEBUG`。各入力で全版を1回ずつ予熱した後、2版は交互、4版は開始位置を1つずつずらした。`long long`、同期を切った cin / cout で統一。起動・入出力・構築・全操作・終了を含む子プロセスの CPU 時間を wait4 で測り、入力と予熱を含む全出力の SHA-256 を公式 hash.json と照合した。コンパイル・照合は計測外。各反復番号の全18入力合計の中央値 [最小–最大]、単位 ms。

| 条件 | 処理系 | main | 変更後 | 短縮 | 短縮回数 |
| --- | --- | ---: | ---: | ---: | ---: |
| 通常 | GCC | 1298.3905 [1286.114–1338.495] | 1105.858 [1088.019–1135.959] | 14.83% | 8/8 |
| 通常 | Clang | 1270.594 [1248.933–1340.202] | 1063.489 [1013.506–1093.138] | 16.30% | 8/8 |
| assert 有効 | GCC | 1270.545 [1267.739–1279.193] | 1087.8445 [1085.247–1090.897] | 14.38% | 4/4 |
| assert 有効 | Clang | 1374.5615 [1369.124–1382.819] | 1058.838 [1033.663–1087.428] | 22.97% | 4/4 |

- 通常の経過時間の合計中央値は GCC 1302.5115 → 1121.006、Clang 1279.066 → 1073.894。Q=50万の9件は全て CPU 時間の中央値が短縮。うち削除率80%の many_pop 2件で GCC 17.46%、Clang 21.86% 短縮した。
- 例と小入力の9件の合計は GCC 20.092 → 20.312（+1.09%）、Clang 20.199 → 20.5235（+1.61%）。assert 有効時は `-DNDEBUG` を `-D_GLIBCXX_ASSERTIONS` に替えた。Clang の random_small_03 は +15.45% とばらついた。小入力単体での短縮は保証しない。

### 別解と同時に回した4反復

| 実装 | GCC 全18入力合計 | Clang 全18入力合計 | GCC small_value 2件 | Clang small_value 2件 |
| --- | ---: | ---: | ---: | ---: |
| 変更後 | 1115.2705 [1102.038–1129.719] | 1049.8085 [1029.542–1130.509] | 241.4965 | 220.3705 |
| multiset | 2164.330 [2127.505–2230.254] | 2590.9595 [2485.097–2698.456] | 434.0315 | 490.946 |
| 2ヒープ | 1503.4155 [1487.289–1593.853] | 1565.486 [1558.458–1690.941] | 343.0765 | 349.182 |
| 座標圧縮＋FastSet | 1281.637 [1250.980–1320.517] | 1284.1115 [1274.451–1293.141] | 213.654 | 215.583 |

合計は両処理系で4回とも変更後が最短。値が −1000～1000 に集中した small_value では、先読みと整列を含めても FastSet 版の中央値が GCC 11.53%、Clang 2.17% 短い。GCC の many_pop でも FastSet 版が 0.35% 先行した。値域が既知で十分狭ければ座標圧縮を省き、個数配列と FastSet をオンラインで使えるが、その条件は計測していない。

RSS も CSV に記録した。wait4 の最大値には親プロセスの起動時メモリが含まれ、変更後の最大値は各回ほぼ 22 MiB で下限に張り付く。構造単体のメモリ差をこの数値からは判定しない。

## 構築と操作の分離

bench.cpp で初期列と操作を事前に生成し、`std::clock` で構築と全操作を別に測った。seed 79200 の予熱後、79201～79210 の10組を版の先後を入れ替えて実行した。各回で取り出した全値と最後のサイズ・両端から作るチェックサムを照合した。下表は合計時間の中央値、単位 ms。

| 入力 | GCC main → 変更後 | Clang main → 変更後 |
| --- | ---: | ---: |
| ランダム50万要素の構築だけ | 7.3685 → 6.1085 | 8.263 → 4.701 |
| 初期131073、乱択で片端を消して挿入、50万操作 | 49.519 → 28.431 | 38.948 → 25.5425 |
| 初期131073、単調増加する値と最小削除、50万操作 | 42.4795 → 13.4735 | 26.9135 → 16.0575 |
| 初期50万、両端を交互に全削除 | 95.285 → 68.708 | 94.9915 → 46.1695 |

全13条件は run.py.txt を参照。全同値、5値、単調減少でも短縮した。GCC の初期2個の乱択は +1.25%（短縮5/10）、追加のみは GCC +1.07%、Clang +0.05%（各4/10）。空から1個の追加と削除を繰り返す条件では Clang +1.17%（4/10）。降下がほぼない条件には安定した改善がない。

## 実装と検証

最小段から2段下がる間は引き続き最小段なので、比較の方向はループの外で決められる。孫が4個あるのは 4i+6 が要素数 n より小さい場合で、i を先に `(n-3)/4` と比較し、n が小さい場合は減算しない。子は反対側の極値なので、優先される孫が今の値より優先されなければ降下を止める。孫の比較同値は左を優先し、同値の子があれば左子、右子の順に従来の候補を復元する。最大段も対称。孫が3個以下の末端は子も含めて選び、孫の親を補正すれば終わる。

- 最良の孫の親だけを調べる案は、入力 `[1,1,0,0,0,0,0]` で先頭から0始まりの ID を振り、数値だけを比較すると、構築後の最小値の ID が2から3に変わるため棄却した。
- order.cpp.txt は三値の全初期列（長さ0～10）、昇順・逆順と5通りの取り出し順、乱択100万操作で main との比較を実施。各処理系・規格で10,477,366回の照合がキーと ID の両方で一致した。等しいキーに対する安定性を新たに保証するものではない。
- test.cpp は状態を持つ比較器、既定構築できない型、空列、重複、末端、コピー・移動・自己移動、保持中の値を渡す push を `std::multiset` と照合する。既存テストと合わせて GCC・Clang の GNU++20 / 23 で各10シード、Clang GNU++23 ASan・UBSan で各5シード通過。単独・重複 include、oj-bundle、該当ドキュメントの実行例も確認した。
- 影響範囲のローカル公式チェッカーは両端優先度キュー18件と全ヘッダ9件を通過した。オンライン提出は行っていない。

## 再現方法

リポジトリ直下から、Library Checker problems `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3` を使う。CPU 番号は環境に合わせる。保存済みの結果を再集計する場合は report.py.txt に渡す CSV の場所を `$w` から `$d` に変更する。official・assert・alternatives の後に wall_ms や rss_kib、syn の後に build_ms や op_ms を追加して各測定値を確認できる。RSS は各反復内の最大、それ以外は合計。

```sh
set -eu
base=44daf967395dba1632ad1a25769c32746b4992ac
d=docs/development/measurements/perf_20261212_minmax
w=$(mktemp -d)
mkdir "$w/main"
git archive "$base" blueberry | tar -x -C "$w/main"
problems=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
python3 "$problems/generate.py" "$problems/data_structure/double_ended_priority_queue/info.toml"
for mode in official assert alternatives
do
  reps=4
  if [ "$mode" = official ]
  then
    reps=8
  fi
  for c in g++ clang++
  do
    taskset -c 2 python3 "$d/official.py.txt" "$c" "$w/main" "$reps" "$problems" "$mode" > "$w/$mode-$c.csv"
    python3 "$d/report.py.txt" "$w/$mode-$c.csv"
  done
done
for c in g++ clang++
do
  taskset -c 2 python3 "$d/run.py.txt" "$c" "$w/main" 10 > "$w/syn-$c.csv"
  python3 "$d/report.py.txt" "$w/syn-$c.csv"
done
```

```sh
export CPPFLAGS="-I.deps/ac-library"
sed 's/namespace blueberry/namespace oldberry/' "$w/main/blueberry/data-structure/double-ended-priority-queue.hpp" > "$w/old.hpp"
oj-bundle "$d/test.cpp" -I . > "$w/bundle.cpp"
for c in g++ clang++
do
  for std in gnu++20 gnu++23
  do
    "$c" -std="$std" -O2 -DNDEBUG -Wall -Wextra -Werror -Wshadow -I"$w" -I. -x c++ "$d/order.cpp.txt" -o "$w/order"
    "$w/order"
    "$c" -std="$std" -O2 -DNDEBUG -Wall -Wextra -Werror -Wshadow "$w/bundle.cpp" -o "$w/bundle"
    "$w/bundle" 20261212
    python3 scripts/check_cpp.py random --compiler "$c" --standard "$std" --jobs 1 --random-runs 10 --random-timeout 30 "$d/test.cpp" tests/random/specialized-structures.cpp
  done
done
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" python3 scripts/check_cpp.py random --compiler clang++ --standard gnu++23 --jobs 1 --random-runs 5 --random-timeout 30 "$d/test.cpp" tests/random/specialized-structures.cpp
python3 scripts/plan_verification.py --event-name pull_request --base "$base" --head HEAD --output "$w/plan.json"
make verify VERIFY_REPEATS=1 VERIFY_PATHS="--output .verification/mm --plan $w/plan.json"
python3 scripts/audit_verify_limits.py --report .verification/mm/current.json --problem-repo "$problems" --output "$w/audit"
```
