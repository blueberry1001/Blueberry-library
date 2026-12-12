# OfflineFenwickTree2D の構築と矩形和（2026-12-12）

比較対象は main の 44daf967395dba1632ad1a25769c32746b4992ac と a3bc6613baacea1ad355782e64c4dab3e34aa3c3 のヘッダ。この後はテストと文書・測定記録のみ。ACL に対応する疎な2次元版はありません。

## 構築

P 個の入力点を辞書順にソートして重複を除き、残った N 個の点を x ごとにまとめると、各 y 列はすでに昇順で重複がありません。
幅 s=1,2,4,… の順に、2s の倍数 i で終わる2区間の和集合を作ります。統合前の列 i−s と列 i は、それぞれ x の圧縮順位で (i−2s,i−s] と (i−s,i] を表します。
右の列だけを置き換えるので左の列も残ります。最終的な列 i は末尾の1ビットが表す幅を持ち、未対の端を含め、従来通り Fenwick Tree の (i−lowbit(i),i] の y を過不足なく持ちます。

各段で扱う区間は重ならず、比較とコピーの回数は O(N)。構築は従来の O(P log(P+1) + N log²(N+1)) から O(P log(P+1) + N log(N+1)) になります。補助列も含めた構築中のメモリは O(P + N log(N+1))、保持メモリは O(N log(N+1)) のままです。事前に x の種類数を確定して y の列数を指定し、点の格納域は余剰容量がある場合だけ縮小します。

矩形和では左右の x を二分探索する回数を計4回から2回に減らし、4つの部分和の加算順と包除順は維持しました。公開 API と半開区間の定義は変えず、座標の既定構築・加減算は不要です。登録時の x と y の等値比較・順序は一貫していることを前提とします。

## 公式入力

[既存の検証コード](../../../../verify/data-structure/point-add-rectangle-sum.test.cpp) を使い、実行ファイルの起動、入力、構築、初期の点加算、全クエリと出力を含めて測定。公式解答と各出力をバイト単位で照合しました。Library Checker のリビジョンは 6a94d97d96c5857de0c4b2a96ff85b49062ce9d3。初期点数とクエリ数はそれぞれ power_of_2_00 が65536、それ以外が10万です。

Xeon Platinum 8573C、Debian 13 の共有 VM、CPU 2 固定。GCC 14.2 と Clang 19.1.7、`-std=gnu++20 -O2 -DNDEBUG`。各版1回暖機後に前後を交互に入れ替え、8組を計測しました。表は main → 今回のプロセス CPU 時間の中央値（ms）と、今回が速かった組数です。[GCC の記録](official-g++.csv) と [Clang の記録](official-clang++.csv) には各回の実時間・CPU 時間・最大 RSS も記録しています。

| 入力 | GCC | 短縮 | Clang | 短縮 |
|---|---:|---:|---:|---:|
| max_random_00 | 678.847 → 620.677 | 8/8 | 745.389 → 702.690 | 7/8 |
| many_points_00 | 602.876 → 548.312 | 8/8 | 681.631 → 641.716 | 8/8 |
| many_queries_00 | 684.697 → 647.272 | 7/8 | 718.412 → 691.212 | 7/8 |
| power_of_2_00 | 415.037 → 385.416 | 8/8 | 413.308 → 398.986 | 8/8 |
| xy_concentrate_00 | 277.532 → 246.871 | 8/8 | 241.538 → 203.109 | 8/8 |

max_random_00 の範囲は GCC 664.189～767.970 → 609.580～640.539、Clang 721.291～781.411 → 693.460～757.877。Clang など一部の範囲は重なります。xy_concentrate_00 の最大 RSS の中央値は GCC 20048 → 15828 KiB、Clang 20050 → 15828 KiB。ほかの4入力では両コンパイラとも本変更と main の中央値差は130 KiB 以下でした。

## 操作別

[ベンチ](bench.cpp) は long long の座標と重みを使用。CPU 2 に固定し、1回暖機後に各12回、実行順を交互に変更しました。mt19937_64 の seed は暖機に10000、本計測に10001～10012を使い、同じ入力同士の結果ハッシュを確認しています。[GCC](g++.csv)、[Clang](clang++.csv) の samples_ms に全回の std::clock の CPU 時間、checksums に両版共通の結果を記録しました。生成・検査の時間は除外しました。

- P=31、4096、100003。uniform は各座標が [0,10⁹) の一様乱数、duplicates は16×16の格子。大規模では辞書順にソート済み、x だけ8種類、y だけ8種類、全点 x=0 も測りました。
- build は構築と破棄、size の取得を max(1,floor(16000/P)) 回行った合計です。入力ベクタのコピーを含みます。他の操作は各2万回です。加算の増分は −1000～1000。全加算後の状態で prefix、矩形和、加算と矩形和がほぼ半々の混合を測りました。
- 共有 VM で、別コアで検証を同時に行った時間帯があります。短い単独操作では実行時のばらつきやメモリ配置の影響を受けます。

以下は main → 今回の中央値（ms）です。P=31、4096 の構築はそれぞれ516回、3回分です。

| P と条件 | GCC | Clang |
|---|---:|---:|
| 31 一様・構築 | 1.376 → 1.227 | 1.398 → 1.274 |
| 4096 一様・構築 | 5.592 → 2.902 | 5.107 → 2.893 |
| 100003 一様・構築 | 70.049 → 40.442 | 66.969 → 40.572 |
| 100003 整列済み・構築 | 57.228 → 25.160 | 53.250 → 24.594 |
| 100003 x が8種類・構築 | 18.499 → 12.003 | 18.554 → 11.362 |
| 100003 y が8種類・構築 | 46.035 → 23.169 | 43.430 → 23.094 |
| 100003 重複・構築 | 7.193 → 7.304 | 6.245 → 6.188 |
| 100003 x が1種類・構築 | 10.518 → 9.369 | 9.852 → 8.495 |
| 100003 一様・加算 | 30.848 → 30.576 | 33.792 → 35.082 |
| 100003 一様・prefix | 24.712 → 24.982 | 25.222 → 25.573 |
| 100003 一様・矩形和 | 83.168 → 81.989 | 87.664 → 82.725 |
| 100003 一様・混合 | 57.538 → 57.878 | 61.019 → 61.052 |
| 100003 重複・矩形和 | 4.424 → 3.220 | 2.973 → 2.295 |

P=100003 の一様構築は両コンパイラとも全12組で短縮しました。範囲は GCC 67.989～194.786 → 35.932～58.599、Clang 65.392～85.791 → 37.139～49.078 ms。重複が多く N が256以下の場合は最初のソートが時間の大半を占め、構築差は小さくなります。

一様加算は Clang で +3.8%、一様混合は GCC で +0.6%、Clang で +0.1% でした。GCC の P=31 重複・混合は 2.447 → 2.619 ms（+7.0%）、Clang の P=4096 一様・prefix は 6.215 → 6.554 ms（+5.5%）、Clang の P=100003 単一 x・prefix は 2.089 → 2.215 ms（+6.0%、12組すべてで増加）でした。

この3条件だけで各6万操作に増やし、別 seed 15201～15212 の12組で再測定しました。main、構築のみを変更した版 only、最終版 compact が先行する順を巡回させました。GCC の P=31 重複・混合は 7.142 → 7.037 ms、Clang の P=4096 一様・prefix は 18.701 → 19.115 ms、Clang の単一 x・prefix は 6.364 → 6.284 ms。大きな悪化は再現せず、短い操作の微小な回帰は否定できません。Clang の P=4096 一様・矩形和は main 67.541、only 67.691、compact 61.407 ms で、x の二分探索を共有する変更を残しました。[GCC の追試](narrow-g++.csv)・[Clang の追試](narrow-clang++.csv)。

## 比較した別案

- 初期版 8c116057bb1fe314ca912f5697bf3b2028b52d67 は x の種類を数えながら y 列も動的に拡張します。上記と同じ手順で操作別10組、公式入力6組を計測しました。max_random_00 の最大 RSS の中央値が GCC 46330 → 47098 KiB となり、最終版では行数を先に確定して割り当てました。[GCC](earlier-g++.csv)・[Clang](earlier-clang++.csv)・[公式入力 GCC](earlier-official-g++.csv)・[公式入力 Clang](earlier-official-clang++.csv)。
- 予備測定は CPU 2、各11000操作、暖機1回後に seed 8839～8842 の4組、各組で順番をシャッフル。trial は初期版、pair は上下 y の和を同時に走査した版、ysort は y の順で全点を再ソートして各列に配る版です。GCC の P=100003 一様構築は trial 52.613 ms、ysort 71.469 ms。pair は小規模な矩形和で速くても大規模で改善が安定せず、重みの型に対する要件を増やす可能性もあり採用しませんでした。[GCC](pilot-g++.csv)・[Clang](pilot-clang++.csv)。
- CPU 0 でも main、trial、最終版 compact を各18000操作、暖機1回、seed 12347～12355 の9組で先行版を巡回させて比較しました。P=100003 一様構築の main → compact は GCC 74.373 → 41.960 ms、Clang 70.999 → 40.699 ms。一様混合は GCC 57.405 → 58.497、Clang 58.843 → 59.925 ms で単独の操作時間が常に改善するとは限りません。[GCC](rec-g++.csv)・[Clang](rec-clang++.csv)。

## 再現手順

リポジトリ直下で実行します。CPU 番号は環境に応じて変更してください。公式入力の生成にはこのリポジトリの verify 環境を使いました。

```sh
set -eu
w=$(mktemp -d)
d=docs/development/measurements/perf_20261212_offline2d
base=44daf967395dba1632ad1a25769c32746b4992ac
mkdir "$w/main"
git archive "$base" blueberry | tar -x -C "$w/main"
python3 scripts/plan_verification.py --base "$base" --head HEAD --event-name pull_request --output "$w/plan.json"
make verify VERIFY_REPEATS=1 VERIFY_PATHS="--output .verification/off2d --plan $w/plan.json"
problems=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
for c in g++ clang++; do
  taskset -c 2 python3 "$d/run.py.txt" "$c" "$w/main" 12 > "$w/raw.csv"
  python3 "$d/summary.py.txt" "$w/raw.csv" > "$w/$c.csv"
  taskset -c 2 python3 "$d/run.py.txt" "$c" "$w/main" 8 "$problems" > "$w/official-$c.csv"
  for std in gnu++20 gnu++23; do
    python3 scripts/check_cpp.py random --compiler "$c" --standard "$std" --random-runs 10 --random-timeout 30 \
      "$d/test.cpp" tests/random/offline-fenwick-tree-2d.cpp
  done
done
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" \
 python3 scripts/check_cpp.py random --compiler clang++ --standard gnu++23 --random-runs 5 --random-timeout 30 \
   "$d/test.cpp" tests/random/offline-fenwick-tree-2d.cpp
oj-bundle "$d/test.cpp" -I . -I .deps/ac-library > "$w/bundle.cpp"
g++ -std=gnu++20 -O2 "$w/bundle.cpp" -o "$w/bundle"
"$w/bundle" 20261212
```
