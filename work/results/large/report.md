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
| 2.1 | all | 6 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.1 | neighborhood_r1 | 6 | 7.08x | 87.0% | 1.7192 | 2.2577 | 0.0% | 27.5% | 100.0% |
| 2.1 | neighborhood_r2 | 6 | 5.94x | 81.7% | 1.5616 | 2.0447 | 0.0% | 16.5% | 100.0% |
| 2.1 | bound_length_only | 6 | 8.23x | 90.8% | 1.9141 | 2.4773 | 0.0% | 33.0% | 100.0% |
| 2.2 | all | 6 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.2 | neighborhood_r1 | 6 | 8.75x | 89.6% | 1.3862 | 1.3964 | 0.0% | 13.6% | 100.0% |
| 2.2 | neighborhood_r2 | 6 | 5.34x | 81.7% | 1.2129 | 1.2486 | 0.0% | 4.6% | 100.0% |
| 2.2 | bound_length_only | 6 | 11.58x | 93.7% | 1.5292 | 1.5610 | 0.0% | 16.4% | 100.0% |
| 2.5 | all | 6 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | neighborhood_r1 | 6 | 2.23x | 70.6% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | neighborhood_r2 | 6 | 1.85x | 54.8% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.5 | bound_length_only | 6 | 6.02x | 93.9% | 1.3019 | 1.3164 | 0.0% | 1.4% | 100.0% |
| 2.9 | all | 6 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | neighborhood_r1 | 6 | 2.73x | 83.5% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | neighborhood_r2 | 6 | 2.23x | 70.6% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 2.9 | bound_length_only | 6 | 3.46x | 93.3% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | all | 6 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | neighborhood_r1 | 6 | 2.72x | 83.5% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | neighborhood_r2 | 6 | 2.23x | 70.6% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3 | bound_length_only | 6 | 3.44x | 93.3% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | all | 6 | 1.00x | 0.0% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | neighborhood_r1 | 6 | 2.70x | 83.5% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | neighborhood_r2 | 6 | 2.21x | 70.6% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |
| 3.1 | bound_length_only | 6 | 3.40x | 93.3% | 1.0000 | 1.0000 | 100.0% | 0.0% | 100.0% |

## Detailed data

- `summary_by_alpha.csv`: aggregate across n and λ.
- `summary_by_condition.csv`: separate result for every n, λ, α, and policy.
- The raw CSV preserves every deterministic trial and selected-length histogram.
