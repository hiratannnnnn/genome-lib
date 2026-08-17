# Length-weighted λ-rearrangement benchmark report

This report is generated from the raw CSV by `summarize_benchmark.sh`.
The baseline is `all`; restricted policies are compared against the same permutation, λ, and α.

Quality is relative to the full-search greedy baseline, not an exact sorting optimum.

## Metrics

- `aggregate_speedup`: total baseline runtime divided by total policy runtime.

- `mean_candidate_reduction`: mean fraction of candidate operations avoided relative to baseline.

- `mean_cost_ratio`: policy weighted cost divided by baseline weighted cost; values above 1 are worse.

- `same_sequence_rate`: fraction of runs with exactly the same operation sequence as baseline.

- `fallback_rate_percent`: fallback iterations divided by all greedy iterations.

## Aggregate by α and policy

| α | Policy | Runs | Speedup | Candidate reduction | Cost ratio | Max cost ratio | Same sequence | Fallback rate | Complete |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1.1 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 1.1 | neighborhood_r1 | 40 | 1.05x | 9.7% | 1.2793 | 2.0952 | 25.0% | 25.2% | 100.0% |
| 1.1 | neighborhood_r2 | 40 | 0.98x | 4.2% | 1.1998 | 1.8193 | 25.0% | 22.7% | 100.0% |
| 1.1 | bound_length_only | 40 | 1.12x | 26.0% | 1.2965 | 1.8119 | 27.5% | 28.1% | 100.0% |
| 1.5 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 1.5 | neighborhood_r1 | 40 | 1.28x | 18.8% | 1.5486 | 2.5866 | 25.0% | 28.6% | 100.0% |
| 1.5 | neighborhood_r2 | 40 | 1.17x | 13.2% | 1.4230 | 2.8281 | 25.0% | 26.5% | 100.0% |
| 1.5 | bound_length_only | 40 | 1.37x | 32.6% | 1.5352 | 2.5236 | 27.5% | 32.5% | 100.0% |
| 1.9 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 1.9 | neighborhood_r1 | 40 | 1.34x | 24.0% | 2.0962 | 5.6250 | 25.0% | 29.4% | 100.0% |
| 1.9 | neighborhood_r2 | 40 | 1.40x | 22.4% | 1.8624 | 4.9695 | 25.0% | 25.8% | 100.0% |
| 1.9 | bound_length_only | 40 | 1.44x | 40.4% | 2.0013 | 4.9284 | 2.5% | 43.3% | 100.0% |
| 2 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2 | neighborhood_r1 | 40 | 1.78x | 33.9% | 2.2508 | 6.5311 | 25.0% | 38.0% | 100.0% |
| 2 | neighborhood_r2 | 40 | 2.08x | 34.8% | 1.9954 | 5.7705 | 25.0% | 31.6% | 100.0% |
| 2 | bound_length_only | 40 | 1.87x | 50.5% | 2.1611 | 5.4931 | 2.5% | 51.9% | 100.0% |
| 2.01 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.01 | neighborhood_r1 | 40 | 1.92x | 34.6% | 2.2761 | 6.6759 | 25.0% | 38.0% | 100.0% |
| 2.01 | neighborhood_r2 | 40 | 2.16x | 34.5% | 2.0091 | 5.8994 | 25.0% | 32.0% | 100.0% |
| 2.01 | bound_length_only | 40 | 2.00x | 51.1% | 2.1847 | 5.6155 | 2.5% | 51.9% | 100.0% |
| 2.1 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.1 | neighborhood_r1 | 40 | 4.58x | 41.7% | 2.0057 | 4.6858 | 25.0% | 24.9% | 100.0% |
| 2.1 | neighborhood_r2 | 40 | 4.44x | 42.3% | 1.8626 | 4.1235 | 25.0% | 19.9% | 100.0% |
| 2.1 | bound_length_only | 40 | 5.31x | 61.2% | 2.2799 | 3.7485 | 0.0% | 37.1% | 100.0% |
| 2.2 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.2 | neighborhood_r1 | 40 | 8.18x | 56.2% | 1.4704 | 1.8070 | 25.0% | 12.4% | 100.0% |
| 2.2 | neighborhood_r2 | 40 | 7.13x | 54.3% | 1.2568 | 1.4489 | 25.0% | 7.5% | 100.0% |
| 2.2 | bound_length_only | 40 | 10.32x | 76.3% | 1.8667 | 2.8536 | 0.0% | 19.4% | 100.0% |
| 2.5 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | neighborhood_r1 | 40 | 6.25x | 56.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | neighborhood_r2 | 40 | 5.43x | 46.8% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | bound_length_only | 40 | 13.74x | 82.2% | 1.2378 | 1.3000 | 0.0% | 4.3% | 100.0% |
| 2.9 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | neighborhood_r1 | 40 | 7.67x | 64.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | neighborhood_r2 | 40 | 6.39x | 56.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | bound_length_only | 40 | 9.87x | 85.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | neighborhood_r1 | 40 | 7.64x | 64.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | neighborhood_r2 | 40 | 6.36x | 56.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | bound_length_only | 40 | 9.81x | 85.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | neighborhood_r1 | 40 | 7.60x | 64.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | neighborhood_r2 | 40 | 6.30x | 56.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | bound_length_only | 40 | 9.84x | 85.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 4 | all | 40 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 4 | neighborhood_r1 | 40 | 7.68x | 64.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 4 | neighborhood_r2 | 40 | 6.31x | 56.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 4 | bound_length_only | 40 | 9.97x | 85.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |

## Detailed data

- `summary_by_alpha.csv`: aggregate across n and λ.
- `summary_by_condition.csv`: separate result for every n, λ, α, and policy.
- The raw CSV preserves every deterministic trial and selected-length histogram.
