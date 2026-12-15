#!/bin/sh

set -eu

if [ "$#" -ne 2 ]; then
	printf '%s\n' "Usage: $0 RAW_CSV OUTPUT_DIRECTORY"
	exit 1
fi

raw=$1
outdir=$2

if [ ! -f "$raw" ]; then
	printf 'Raw benchmark file not found: %s\n' "$raw"
	exit 1
fi
mkdir -p "$outdir"

awk -F, '
BEGIN { OFS = "," }
NR == 1 { next }
{
	key = $4 SUBSEP $5 SUBSEP $6 SUBSEP $8
	runs[key]++
	completed[key] += $18
	current_ms[key] += $12
	base_ms[key] += $12 * $13
	mean_speedup[key] += $13
	min_speedup[key] = (runs[key] == 1 || $13 < min_speedup[key]) ? $13 : min_speedup[key]
	max_speedup[key] = (runs[key] == 1 || $13 > max_speedup[key]) ? $13 : max_speedup[key]
	mean_reduction[key] += $21
	mean_cost_ratio[key] += ($19 != 0 ? $11 / $19 : 1.0)
	cost_ratio = ($19 != 0 ? $11 / $19 : 1.0)
	max_cost_ratio[key] = (runs[key] == 1 || cost_ratio > max_cost_ratio[key]) ? cost_ratio : max_cost_ratio[key]
	mean_cost_gap[key] += ($19 != 0 ? 100.0 * $20 / $19 : 0.0)
	cost_gap = ($19 != 0 ? 100.0 * $20 / $19 : 0.0)
	max_cost_gap[key] = (runs[key] == 1 || cost_gap > max_cost_gap[key]) ? cost_gap : max_cost_gap[key]
	mean_elapsed[key] += $12
	same_sequence[key] += $22
	mean_match[key] += $23
	fallbacks[key] += $17
	iterations[key] += $9
	candidates[key] += $14
}
END {
	print "n,lambda,alpha,policy,runs,completion_rate,aggregate_speedup,mean_speedup,min_speedup,max_speedup,mean_candidate_reduction,mean_cost_ratio,max_cost_ratio,mean_cost_gap_percent,max_cost_gap_percent,mean_elapsed_ms,same_sequence_rate,mean_operation_match_fraction,mean_fallbacks_per_run,fallback_rate_percent,mean_iterations,mean_candidates"
	for (key in runs) {
		split(key, a, SUBSEP)
		count = runs[key]
		printf "%s,%s,%s,%s,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n",
			a[1], a[2], a[3], a[4], count,
			completed[key] / count,
			(current_ms[key] != 0 ? base_ms[key] / current_ms[key] : 0.0),
			mean_speedup[key] / count, min_speedup[key], max_speedup[key],
			mean_reduction[key] / count,
			mean_cost_ratio[key] / count, max_cost_ratio[key],
			mean_cost_gap[key] / count, max_cost_gap[key],
			mean_elapsed[key] / count,
			same_sequence[key] / count, mean_match[key] / count,
			fallbacks[key] / count,
			(iterations[key] != 0 ? 100.0 * fallbacks[key] / iterations[key] : 0.0),
			iterations[key] / count, candidates[key] / count
	}
}' "$raw" \
	| LC_ALL=C sort -t, -k3,3n -k1,1n -k2,2n -k4,4 \
	> "$outdir/summary_by_condition.csv"

awk -F, '
BEGIN { OFS = "," }
NR == 1 { next }
{
	key = $3 SUBSEP $4
	runs[key] += $5
	completed[key] += $5 * $6
	base_ms[key] += $5 * $7 * $16
	current_ms[key] += $5 * $16
	mean_speedup[key] += $5 * $8
	mean_reduction[key] += $5 * $11
	mean_cost_ratio[key] += $5 * $12
	max_cost_ratio[key] = (seen[key] == 0 || $13 > max_cost_ratio[key]) ? $13 : max_cost_ratio[key]
	mean_cost_gap[key] += $5 * $14
	max_cost_gap[key] = (seen[key] == 0 || $15 > max_cost_gap[key]) ? $15 : max_cost_gap[key]
	mean_elapsed[key] += $5 * $16
	same_sequence[key] += $5 * $17
	mean_match[key] += $5 * $18
	fallbacks[key] += $5 * $19
	iterations[key] += $5 * $21
	candidates[key] += $5 * $22
	seen[key]++
}
END {
	print "alpha,policy,runs,completion_rate,aggregate_speedup,mean_speedup,mean_candidate_reduction,mean_cost_ratio,max_cost_ratio,mean_cost_gap_percent,max_cost_gap_percent,mean_elapsed_ms,same_sequence_rate,mean_operation_match_fraction,mean_fallbacks_per_run,fallback_rate_percent,mean_iterations,mean_candidates"
	for (key in runs) {
		split(key, a, SUBSEP)
		count = runs[key]
		printf "%s,%s,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n",
			a[1], a[2], count, completed[key] / count,
			(current_ms[key] != 0 ? base_ms[key] / current_ms[key] : 0.0),
			mean_speedup[key] / count, mean_reduction[key] / count,
			mean_cost_ratio[key] / count, max_cost_ratio[key],
			mean_cost_gap[key] / count, max_cost_gap[key],
			mean_elapsed[key] / count, same_sequence[key] / count,
			mean_match[key] / count, fallbacks[key] / count,
			(iterations[key] != 0 ? 100.0 * fallbacks[key] / iterations[key] : 0.0),
			iterations[key] / count, candidates[key] / count
	}
}' "$outdir/summary_by_condition.csv" \
	| LC_ALL=C sort -t, -k1,1n -k2,2 \
	> "$outdir/summary_by_alpha.csv"

{
	printf '%s\n' '# Length-weighted λ-rearrangement benchmark report'
	printf '\n%s\n' 'This report is generated from the raw CSV by `summarize_benchmark.sh`.'
	printf '%s\n\n' 'The baseline is `all`; restricted policies are compared against the same permutation, λ, and α.'
	printf '%s\n\n' 'Quality is relative to the full-search greedy baseline, not an exact sorting optimum.'
	printf '%s\n\n' '## Metrics'
	printf '%s\n\n' '- `aggregate_speedup`: total baseline runtime divided by total policy runtime.'
	printf '%s\n\n' '- `mean_candidate_reduction`: mean fraction of candidate operations avoided relative to baseline.'
	printf '%s\n\n' '- `mean_cost_ratio`: policy weighted cost divided by baseline weighted cost; values above 1 are worse.'
	printf '%s\n\n' '- `same_sequence_rate`: fraction of runs with exactly the same operation sequence as baseline.'
	printf '%s\n\n' '- `fallback_rate_percent`: fallback iterations divided by all greedy iterations.'
	printf '%s\n\n' '## Aggregate by α and policy'
	printf '%s\n' '| α | Policy | Runs | Speedup | Candidate reduction | Cost ratio | Max cost ratio | Same sequence | Fallback rate | Complete |'
	printf '%s\n' '|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|'
	awk -F, 'NR > 1 {
		printf "| %s | %s | %s | %.2fx | %.1f%% | %.4f | %.4f | %.1f%% | %.1f%% | %.1f%% |\n",
			$1, $2, $3, $5, 100.0 * $7, $8, $9, 100.0 * $13, $16, 100.0 * $4
	}' "$outdir/summary_by_alpha.csv"
	printf '\n%s\n' '## Detailed data'
	printf '\n%s\n' '- `summary_by_alpha.csv`: aggregate across n and λ.'
	printf '%s\n' '- `summary_by_condition.csv`: separate result for every n, λ, α, and policy.'
	printf '%s\n' '- The raw CSV preserves every deterministic trial and selected-length histogram.'
} > "$outdir/report.md"

printf 'Wrote %s/report.md, summary_by_alpha.csv, and summary_by_condition.csv\n' "$outdir"
