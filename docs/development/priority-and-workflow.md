# ライブラリ優先度基準と低コスト高速開発ワークフロー

2026-12-31 時点の監査結果を踏まえ、「全ライブラリへ一律に重い計測・検証コストを投下する」運用から、**頻出・重要な実装へ資源を集中しつつ低コストかつ高速に開発・保守する運用**へ切り替えるための基準メモ。

## 1. 監査で見えた維持コストの原因

| 指標 | 監査結果 |
| --- | --- |
| リポジトリ総容量（`main` @ `44daf96`） | **72.7 MB / 4,967 ファイル**（うち `docs/development/` が **65.19 MB・89.7%・3,874 ファイル**） |
| 統合対象 38 PR の追加規模 | 本体 `blueberry/` **+2,034 行（233 KB）** / テスト `tests/` **+1,597 行（128 KB）** に対し、`benchmark/` + `docs/development/measurements/` が **+44,470 行（4.8 MB）** |
| PR・ブランチ運用 | Open PR **39 件**（多段スタック 5 系統）、ローカルブランチ **29 本**、worktree **12 個**、リモートブランチ **104 本** |
| テスト発見漏れ | 12 月 PR 群の有用な正誤テスト多数が `benchmark/`・`docs/development/measurements/` に留まり、通常 CI（`tests/`・`verify/`）で実行されていなかった |
| CI の無駄 | Node 20 非推奨 action、`verify` 内の `make docs`・Jekyll 二重ビルド、無関係 PR での `dynamic-fenwick-performance` 常時実行、`verify` 失敗後の `performance-screen` 実行 |

## 2. 優先度 3 段階（Tier）の判定基準

次の 4 軸で分類する。

1. **実戦頻度**: ABC/ARC/AGC/ICPC でそのまま呼ぶ・ボトルネックになりやすい頻度
2. **TL 感度**: 制約が大きく定数倍・メモリで TLE/MLE しやすいか
3. **ACL との役割分担**: ACL に同等品がある場合は互換用（Tier 3）に留め、ACL を第一候補とする
4. **保守 ROI**: 実装の複雑さに対して速度改善のリターンが大きいか

### 昇格・降格ルール

- **昇格**: コンテストや実問題で 2 回以上ボトルネック化・TL 余裕不足を確認した場合、または他ライブラリ（例: `HLD`、`FPS`）の支配項になっている場合
- **降格**: 半年以上使わず ACL・他実装で代替できる場合、または定数倍改善の余地より保守・テスト負荷が大きい場合
- **新規追加時**: まず Tier 2 相当の最小・安全な実装＋公式 verify＋軽量ランダムテストで追加し、必要性が実測されたものだけ Tier 1 へ引き上げる

## 3. Tier 別の高速化・検証・証跡予算

| Tier | 対象方針 | 高速化の基準 | 検証要件 | 測定ログの保存方針 |
| --- | --- | --- | --- | --- |
| **Tier 1（最優先）** | 高頻度コア・支配項になりやすい基盤 | 実用最速クラスを目標。I/O・構築・クエリ・メモリを分けて計測し、ボトルネックを優先改善 | 公式 LC verify + 境界/ランダムテスト（`tests/random/`）+ GCC/Clang 20/23 | Markdown 要約表＋再現コマンド 1 本のみ commit。生の JSONL/CSV/log は `.benchmark/`（gitignore）または CI artifact |
| **Tier 2（準優先）** | たまに重要になり難問の決め手になる実装 | 正しい漸近計算量＋明らかな無駄除去＋TL 余裕確保（目安 50% 未満）。数%単位の深追いはしない | 公式 LC verify（または対応テスト）+ `tests/random/` | 大きな改善・回帰判断時のみ短い要約表を PR 本文か個別 doc へ記載 |
| **Tier 3（凍結・保守専用）** | 低頻度特化・ACL 互換ラッパー | **原則高速化しない**（バグ修正・警告/互換修正・重大な退行修正のみ） | 既存 compile / verify / test の維持のみ | 新規ベンチマーク・計測ログを追加しない |

## 4. 全 124 公開ライブラリの Tier 分類

（`.verify-helper/docs/static/_data/libraries.yml` 全 124 件を網羅）

### Tier 1（最優先・61 件）

| 分類 | ヘッダ（`blueberry/` 以下） |
| --- | --- |
| `extra-fast/`（11 件） | `extra-fast/affine-sum-segment-tree.hpp`, `extra-fast/bitset.hpp`, `extra-fast/fenwick-tree.hpp`, `extra-fast/formal-power-series.hpp`, `extra-fast/hash-map.hpp`, `extra-fast/implicit-treap.hpp`, `extra-fast/ordered-map.hpp`, `extra-fast/range-add-sum.hpp`, `extra-fast/segment-tree.hpp`, `extra-fast/static-rmq.hpp`, `extra-fast/wavelet-matrix.hpp` |
| `utility/`（4 件） | `utility/contest-fast-io.hpp`, `utility/contest-helpers.hpp`, `utility/contest-template.hpp`, `utility/fast-io.hpp` |
| `data-structure/`（20 件） | `data-structure/aggregate-deque.hpp`, `data-structure/aggregate-queue.hpp`, `data-structure/disjoint-sparse-table.hpp`, `data-structure/double-ended-priority-queue.hpp`, `data-structure/dual-segment-tree.hpp`, `data-structure/dynamic-fenwick-tree.hpp`, `data-structure/dynamic-li-chao-tree.hpp`, `data-structure/fast-set.hpp`, `data-structure/implicit-treap.hpp`, `data-structure/li-chao-tree.hpp`, `data-structure/linear-rmq.hpp`, `data-structure/offline-fenwick-tree-2d.hpp`, `data-structure/ordered-multiset.hpp`, `data-structure/ordered-set.hpp`, `data-structure/potential-union-find.hpp`, `data-structure/rollback-union-find.hpp`, `data-structure/segment-tree-beats.hpp`, `data-structure/sparse-table.hpp`, `data-structure/wavelet-matrix.hpp`, `data-structure/weighted-wavelet-matrix.hpp` |
| `graph/`（13 件） | `graph/centroid-decomposition.hpp`, `graph/cycle-detection.hpp`, `graph/dijkstra.hpp`, `graph/heavy-light-decomposition.hpp`, `graph/hopcroft-karp.hpp`, `graph/linear-lca.hpp`, `graph/low-link.hpp`, `graph/lowest-common-ancestor.hpp`, `graph/min-cost-flow.hpp`, `graph/minimum-spanning-forest.hpp`, `graph/rerooting.hpp`, `graph/topological-sort.hpp`, `graph/tree-diameter.hpp` |
| `math/`（9 件） | `math/bitwise-convolution.hpp`, `math/combinations.hpp`, `math/factorize.hpp`, `math/formal-power-series.hpp`, `math/linear-recurrence.hpp`, `math/longest-increasing-subsequence.hpp`, `math/matrix.hpp`, `math/prime-sieve.hpp`, `math/sparse-exp.hpp` |
| `string/`（4 件） | `string/aho-corasick.hpp`, `string/manacher.hpp`, `string/prefix-function.hpp`, `string/suffix-automaton.hpp` |

### Tier 2（準優先・43 件）

| 分類 | ヘッダ（`blueberry/` 以下） |
| --- | --- |
| `data-structure/`（15 件） | `data-structure/binary-trie.hpp`, `data-structure/dynamic-fenwick-tree-2d.hpp`, `data-structure/dynamic-sqrt-tree.hpp`, `data-structure/kd-tree.hpp`, `data-structure/persistent-binary-trie.hpp`, `data-structure/persistent-segment-tree.hpp`, `data-structure/persistent-union-find.hpp`, `data-structure/range-parallel-union-find.hpp`, `data-structure/rectangle-union.hpp`, `data-structure/slope-trick.hpp`, `data-structure/sqrt-tree.hpp`, `data-structure/static-range-distinct.hpp`, `data-structure/static-range-inversions.hpp`, `data-structure/static-range-lis.hpp`, `data-structure/static-range-mode.hpp` |
| `graph/`（10 件） | `graph/assignment.hpp`, `graph/biconnected-components.hpp`, `graph/cartesian-tree.hpp`, `graph/contour-query.hpp`, `graph/euler-tour-tree.hpp`, `graph/eulerian-trail.hpp`, `graph/link-cut-tree.hpp`, `graph/maximum-independent-set.hpp`, `graph/rooted-tree-isomorphism.hpp`, `graph/static-top-tree.hpp` |
| `math/`（14 件） | `math/discrete-log.hpp`, `math/divisor-convolution.hpp`, `math/enumerate-quotients.hpp`, `math/fraction.hpp`, `math/kth-root-integer.hpp`, `math/mod-sqrt.hpp`, `math/multipoint-evaluation.hpp`, `math/polynomial-interpolation.hpp`, `math/polynomial-product.hpp`, `math/primitive-root.hpp`, `math/sample-point-shift.hpp`, `math/subset-convolution.hpp`, `math/taylor-shift.hpp`, `math/stirling-second.hpp` |
| `string/`（4 件） | `string/count-subsequences.hpp`, `string/eertree.hpp`, `string/longest-common-substring.hpp`, `string/lyndon-factorization.hpp` |

### Tier 3（凍結・保守専用・20 件）

| 分類 | ヘッダ（`blueberry/` 以下） | 理由 |
| --- | --- | --- |
| ACL 互換ラッパー（4 件） | `data-structure/disjoint-set-union.hpp`, `data-structure/fenwick-tree.hpp`, `data-structure/segment-tree.hpp`, `string/z-algorithm.hpp` | 標準機能は ACL が第一候補 |
| `data-structure/`（6 件） | `data-structure/partially-retroactive-priority-queue.hpp`, `data-structure/persistent-array.hpp`, `data-structure/persistent-queue.hpp`, `data-structure/range-sort-range-product.hpp`, `data-structure/skew-heap.hpp`, `data-structure/splay-slope-trick.hpp` | 低頻度・特殊用途 |
| `graph/`（5 件） | `graph/clique-enumeration.hpp`, `graph/complement-components.hpp`, `graph/count-spanning-trees.hpp`, `graph/dynamic-top-tree.hpp`, `graph/triangle-enumeration.hpp` | 低頻度・特殊用途 |
| `math/`（5 件） | `math/bell.hpp`, `math/bernoulli.hpp`, `math/montmort.hpp`, `math/partition.hpp`, `math/tetration-mod.hpp` | 低頻度・公式組合せ系 |

合計: Tier 1（61）+ Tier 2（43）+ Tier 3（20）= **124 件**（`libraries.yml` 全件と一致）。

## 5. 低コスト・高速に開発を回すための運用ルール

1. **1 トピック 1 ブランチ・同時 Open PR は最大 2〜3 本**
   - 多段スタック PR（base が `main` 以外の PR 連鎖）を作らない。
   - マージしたら即座にローカルブランチ・リモートブランチ・worktree を削除し、WSL を `pull --ff-only origin main` で同期する。
2. **生ログを git へ大量コミットしない**
   - 既存 `docs/development/measurements/` は証跡として履歴に残すが、**今後の新規測定では** `.jsonl` / 大規模 `.csv` / `.log` / 一時 `.hpp.txt` を commit しない。
   - 代わりに、PR 本文または簡潔な測定メモに「環境・コマンド・中央値/最小値の比較表・棄却理由」だけを残す。
3. **正誤テストを `benchmark/` や `docs/` に埋めない**
   - 回帰テスト・互換性テストは最初から `tests/random/*.cpp`（または `tests/test_*_random.py`）へ置く。
   - Python から C++ コンパイラを呼ぶテストを `tests/` に足した場合は、必ず `scripts/run_ci_unit_tests.py` の `CPP_MODULES` にも登録する。
4. **ローカル確認は段階的に回す**
   - 開発中: 変更対象の `python3 scripts/check_cpp.py ...` と `python3 scripts/library_checker_coverage.py --check` / 対象 unittest のみ実行（数秒で回す）。
   - push 前: GCC / Clang × `gnu++20` / `gnu++23`、影響のある `make verify`、`make docs` をまとめて実行。
5. **生成ファイルは最後に 1 回だけ再生成**
   - `library_verification.json` / `library_checker.json` / `docs/library-checker-checklist.md` / `docs/verification-gaps.md` は手で衝突解決せず、`python3 scripts/library_checker_coverage.py` で再生成する。
6. **CI コスト削減（本統合 PR で実施）**
   - GitHub Actions を Node 24 対応の最新メジャー（`cache@v6`, `upload-artifact@v7`, `download-artifact@v8`, `upload-pages-artifact@v5`, `configure-pages@v6`, `deploy-pages@v5`）へ更新。
   - `verify` 内の `make docs`・Jekyll preflight 二重ビルドを `mode == 'full'` 時のみ実行。
   - `dynamic-fenwick-performance` を `dynamic-fenwick-tree.hpp`・関連ベンチ・`mode == 'full'` 時のみ実行。
   - `performance-screen` を `verify` 成功かつ `compile_required == 'true'` 時のみ実行。

## 6. 2026-12-31 監査結果の記録（除外・保留・未統合資産）

### 統合 PR から除外した項目
- **PR `#108`（`codex/perf-20261212-bit`, Draft）**: Fenwick Tree 4096 間隔パディング。`bit-recheck` にて端点集中負荷の回帰（GCC N=4096 先頭 +22.4%、Clang N=1,000,003 両端 +21.1%）が確認されており除外。
- **PR `#98` の `FenwickTree::add` ループ変更**: 一様・固定間隔加算で GCC +15.5% / Clang +18.4% の回帰が報告されているため、同一レイアウトのまま `add()` のみ `main` の 1 始まりループへ復元。
- **PR `#107` の `triangle-enumeration.hpp` 最適化**: Tier 3 かつ `graph-tri` にて汎用ハッシュコールバックで +32〜38% の回帰が確認されているため除外（`hopcroft-karp`, `low-link`, `clique-enumeration` の改善は採用）。

### 監査証跡ブランチ（リモート保持・全マージはしない）
- `origin/codex/perf-20261212-bit-recheck`（`#108` 端点回帰の追試データ）
- `origin/codex/perf-20261212-ds-audit`（`#104` / `#112` 再現監査・`summary.py.txt` 欠損検出修正の根拠）
- `origin/codex/perf-20261212-ds-trials`（却下した Beats / BinaryTrie / PST 試作の測定）
- `origin/codex/perf-20261212-graph-review`（`#121` / `#126` 独立追試・却下したトポロジカルソート試作）
- `origin/codex/perf-20261212-graph-tri`（`#107` 三角形列挙コールバック回帰の分離測定）

### 未マージの Oct 2026 資産（`origin/perf/hld-api-2026-10-04` 保持・別タスクで選別）
5 本の累積チェーン（`feat/dominator-general-matching` → `improve/static-top-tree-docs-performance` → `feat/closest-pair` → `feat/offline-dynamic-component-sum` → `perf/hld-api-2026-10-04`）に以下 6 個の未公開ライブラリが含まれる。`main` と 11 箇所競合し、AOJ verify / Fastest 取得 / 旧スタイルコメント・assert の課題が残るため、本統合 PR には混ぜずリモート `origin/perf/hld-api-2026-10-04` を保持して必要時に Tier 別に切り出す。

| ライブラリ | 想定 Tier |
| --- | --- |
| `geometry/convex-hull.hpp` | Tier 2 |
| `geometry/closest-pair.hpp` | Tier 2 |
| `geometry/furthest-pair.hpp` | Tier 2 |
| `graph/dominator-tree.hpp` | Tier 2 |
| `graph/general-matching.hpp` | Tier 2〜3 |
| `graph/offline-dynamic-component-sum.hpp` | Tier 3 |

## 7. 次に取り組む優先ロードマップ（Tier 1/2 限定）

1. `graph/topological-sort.hpp`（Tier 1）の公式 verify 追加（Issue #24、現在 `docs/verification-gaps.md` で公式 verify なし）
2. `data/library-checker-problems.json`（2026-09-18 時点スナップショット）の更新と Tier 1/2 の欠落確認
3. `benchmark/`（399 ファイル）と `benchmarks/`（57 ファイル）の段階的整理、および新規 PR での生ログ抑制の定着
4. 残り Tier 1/2 ヘッダへの直接 `#include <cstddef>` 補完と `move noexcept` 整備（編集時に順次適用）
