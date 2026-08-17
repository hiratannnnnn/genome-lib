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
