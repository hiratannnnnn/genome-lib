# Validation results

These files are generated from the implementation in `../lw_greedy.c`.  The
full-search `all` policy is the reference for the same deterministic
permutation, `n`, `lambda`, `alpha`, and model.  Restricted policies are
`bound_length_only`, `neighborhood_r1`, and `neighborhood_r2`.

The canonical human-readable report is the Japanese document
[`docs/miranda/length_weighted_experiment_report.md`](../../docs/miranda/length_weighted_experiment_report.md).
This directory contains raw and machine-readable supporting data.

Here, “quality” means quality relative to the full-search greedy baseline,
not an exact optimum for the sorting problem.  The baseline itself is still a
greedy algorithm.

## Experiments

### Medium validation

Command:

```sh
./work/lw_benchmark --trials 5 --seed 20260816 \
  --n-list 16,32 --lambda-list 3,6,12,24 \
  --alphas 1.1,1.5,1.9,2.0,2.01,2.1,2.2,2.5,2.9,3.0,3.1,4.0 \
  --output work/results/raw_medium.csv
./work/summarize_benchmark.sh work/results/raw_medium.csv work/results/medium
```

This contains 1,920 trial-policy rows: 40 rows per alpha and policy, with
five deterministic permutations for each `(n, lambda)` pair.

### Larger validation

```sh
./work/lw_benchmark --trials 3 --seed 20260817 \
  --n-list 64 --lambda-list 6,12 \
  --alphas 2.1,2.2,2.5,2.9,3.0,3.1 \
  --output work/results/raw_large.csv
./work/summarize_benchmark.sh work/results/raw_large.csv work/results/large
```

This contains 144 rows and checks whether the middle-regime behavior persists
at `n=64`.  A separate one-trial stress run at `n=64, lambda=24` is stored in
`raw_large_lambda24.csv` and `large_lambda24/`; it is useful for scale, but is
not treated as a statistical conclusion because it has only one permutation
per alpha.

## Reading the data

- `raw_*.csv` preserves every run, seed, selected operation-length
  histogram, runtime, candidate count, cost, sequence match, and fallback
  count.
- `*/summary_by_condition.csv` separates every `n`, `lambda`, `alpha`, and
  policy combination.
- `*/summary_by_alpha.csv` aggregates across `n` and `lambda`.
- The human-readable table is the Japanese report linked above.

The important quality metric is `mean_cost_ratio`: a value of `1.0` matches
the full baseline cost, while a value greater than `1.0` means the restricted
policy used more weighted sorting cost.  Runtime speedup is wall-clock based;
candidate reduction is the more stable implementation-level effort measure.

## Observed behavior

From the medium validation:

- At `alpha=2.1`, `bound_length_only` reduced candidates by 61.2% and gave a
  5.31x aggregate speedup, but its mean cost ratio was 2.2799 and its exact
  operation-sequence match rate was 0%.
- At `alpha=2.2`, `bound_length_only` reached 10.32x and 76.3% candidate
  reduction, but the mean cost ratio was still 1.8667.  Radius 2 reduced the
  cost ratio to 1.2568, at 7.13x speedup.
- At `alpha=2.5`, radius 1 matched the baseline cost and sequence in all 40
  rows while reducing candidates by 56.2% and reaching 6.25x speedup.
  `bound_length_only` was faster (13.74x) but had a 1.2378 mean cost ratio and
  never matched the complete sequence.
- At `alpha=2.9` and above, all restricted policies matched the baseline in
  this validation.  `bound_length_only` reduced candidates by 85.2% and gave
  about 9.8x speedup.
- Near `alpha=1.1`, restriction was less reliable: radius 2 was slightly
  slower than the full search on aggregate, and both restricted policies had
  cost ratios above 1.0.

All measured runs completed sorting.  These are empirical observations, not
approximation guarantees.
