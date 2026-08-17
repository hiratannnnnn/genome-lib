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
| 2.1 | all | 1 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.1 | neighborhood_r1 | 1 | 13.89x | 92.2% | 2.2649 | 2.2649 | 0.0% | 43.3% | 100.0% |
| 2.1 | neighborhood_r2 | 1 | 14.03x | 92.2% | 1.8371 | 1.8371 | 0.0% | 40.2% | 100.0% |
| 2.1 | bound_length_only | 1 | 12.54x | 91.6% | 2.2605 | 2.2605 | 0.0% | 54.2% | 100.0% |
| 2.2 | all | 1 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.2 | neighborhood_r1 | 1 | 25.16x | 96.1% | 1.3269 | 1.3269 | 0.0% | 13.8% | 100.0% |
| 2.2 | neighborhood_r2 | 1 | 21.90x | 95.6% | 1.1451 | 1.1451 | 0.0% | 4.0% | 100.0% |
| 2.2 | bound_length_only | 1 | 29.62x | 96.9% | 1.5470 | 1.5470 | 0.0% | 15.1% | 100.0% |
| 2.5 | all | 1 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | neighborhood_r1 | 1 | 11.49x | 96.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | neighborhood_r2 | 1 | 9.76x | 94.1% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | bound_length_only | 1 | 28.01x | 98.6% | 1.3211 | 1.3211 | 0.0% | 1.2% | 100.0% |
| 2.9 | all | 1 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | neighborhood_r1 | 1 | 14.07x | 97.9% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | neighborhood_r2 | 1 | 11.57x | 96.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | bound_length_only | 1 | 18.13x | 99.1% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | all | 1 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | neighborhood_r1 | 1 | 13.97x | 97.9% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | neighborhood_r2 | 1 | 11.48x | 96.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | bound_length_only | 1 | 17.76x | 99.1% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | all | 1 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | neighborhood_r1 | 1 | 13.72x | 97.9% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | neighborhood_r2 | 1 | 11.40x | 96.2% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | bound_length_only | 1 | 17.57x | 99.1% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |

## Detailed data

- `summary_by_alpha.csv`: aggregate across n and λ.
- `summary_by_condition.csv`: separate result for every n, λ, α, and policy.
- The raw CSV preserves every deterministic trial and selected-length histogram.
