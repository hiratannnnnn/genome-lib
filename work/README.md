# Length-weighted λ-rearrangement experiments

This directory contains an independent implementation and benchmark for the
unsigned inversion-based greedy algorithm from Miranda et al. (2020).

The implementation uses the repository's usual permutation convention:

- positions and values are zero-indexed;
- an unsigned reversal `rho(i,j)` reverses the inclusive interval `[i,j]`;
- a transposition `tau(i,j,k)` exchanges `[i,j)` and `[j,k)`;
- the operation length is `j-i+1` for a reversal and `k-i` for a
  transposition.

Only the original λ-rearrangement constraint is enforced: every operation has
length in `[2, lambda]`.  In particular, this experiment does not enforce the
different λ-permutation invariant used by the archived 2021 code.

## Build and test

```sh
make -C ..
make -C work test
```

The test program checks the theoretical length calculation against brute force,
the fallback path, operation validity, and sorting termination.

## Benchmark

```sh
make -C work benchmark
./work/lw_benchmark --trials 2 --seed 42 \
  --n-list 10,18 --lambda-list 3,6,10 \
  --output /tmp/lw_results.csv
```

The default alpha list is:

```text
1.1,1.5,1.9,2.0,2.01,2.1,2.2,2.5,2.9,3.0,3.1,4.0
```

The CSV contains one row per instance and policy (`all`, `bound_length_only`,
`neighborhood_r1`, and `neighborhood_r2`).  It records the deterministic
instance seed, runtime, candidate and inversion-evaluation counts, total
weighted cost, selected-length histogram, fallback counts, and comparison
with the full-search sequence.

For a readable aggregate report, run:

```sh
./work/summarize_benchmark.sh /tmp/lw_results.csv work/results
```

This produces `work/results/report.md`, `summary_by_alpha.csv`, and
`summary_by_condition.csv`.  The report distinguishes runtime speedup from
quality: a cost ratio above `1.0` means that the restricted policy spent more
weighted cost than the full baseline.

The restricted policies use the default fallback `ALL_LENGTHS`: they search
the requested candidate lengths first and search every valid length for that
iteration if no positive inversion decrease is found.  This is a heuristic;
the implementation makes no approximation claim for restricted policies.

## 符号付き厳密解の実験（lws_exact）

`lws_exact.c`/`lws_exact.h` は、上記の unsigned greedy ヒューリスティックとは別に、
**符号付き**長さ重み付きλ-逆転問題に対する独立した**厳密**ソルバーである。この
モジュール内だけで使う置換の規約として、値は1-indexedで `perm[i]` は
`{-n,...,-1,1,...,n}` を取り、位置 `i` から長さ `k` の符号付き逆転は
`perm[i..i+k-1]` を反転した上で、その範囲の各要素の符号を反転する。

符号付き置換の全状態空間（`n! * 2^n` 状態）を列挙し、Dijkstra で真の最小コストを
求める全探索方式のため、小さい `n` にしかスケールしない（実験では n=3, n=4 を
使用）。既存ライブラリの `identity_permutation`/`next_permutation`
（`permutation.h`）で置換を列挙し、`xmalloc`/`xfree`（`memory.h`）で全てのメモリ
確保を行っている。

`lws_experiment.c` が実際の実験を実行する: サイズ3の全λ-符号付き置換（および
サイズ4のサンプル）に対して、逆転サイズ≤2のみを使った厳密最小コストソートと
サイズ≤3を許した場合を `α ∈ [2,3]` の範囲で比較し、最適解の操作サイズ列を
再構築する。

### ビルドと実行

```sh
make -C work lws_experiment
make -C work run-lws_experiment
```

分析結果は
[docs/miranda/signed_lambda_experiment_report.md](../docs/miranda/signed_lambda_experiment_report.md)、
生の実行ログは [lws_experiment_output.txt](lws_experiment_output.txt) を参照。

## ガジェット独立性の実験（lws_phase2）

`lws_phase2.c` は `lws_exact` を土台に、Phase1で見つかった「3要素の逆転+全符号
反転ガジェット」が複数個・隣接・重複した場合の振る舞いを検証する。独立した
ガジェット同士のコスト加法性、重複ウィンドウの干渉有無、λ-置換に占める割合の
n依存性、k*近傍以外のサイズ（4,5,6）が実際に有益になるケースの有無を扱う。

`lws_exact.c`/`lws_exact.h` はこの実験のために二分ヒープ+早期終了Dijkstra、
操作位置の記録（`op_positions`）、複数操作を任意の順序で適用して結果を確認する
`lws_apply_sequence` を追加拡張している。

### ビルドと実行

```sh
make -C work lws_phase2
make -C work run-lws_phase2       # タスク1〜3（数十秒）
./work/lws_phase2 task4           # タスク4: n=6の全状態を対象とした重い探索（約10分）
```

分析結果は
[docs/miranda/signed_lambda_experiment_phase2_report.md](../docs/miranda/signed_lambda_experiment_phase2_report.md)、
生の実行ログは [lws_phase2_output.txt](lws_phase2_output.txt) と
[lws_phase2_task4_output.txt](lws_phase2_task4_output.txt) を参照。
