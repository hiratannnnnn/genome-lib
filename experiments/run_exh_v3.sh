#!/bin/bash
# Exhaustive re-validation with the 2026-12-20 defaults (merge_three_runs and
# limited_discrepancy on), 4 jobs at a time.
cd ~/genome-lib
ulimit -v 4000000
printf '%s\n' "6 2 0" "6 1 1" "6 0 2" "5 3 0" "5 2 1" "5 1 2" "5 0 3" "4 3 0" "4 2 1" "4 1 2" "4 0 3" |
  xargs -P 4 -L 1 sh -c 'nice -n 10 ./bin/rid_exhaustive_improved $0 $1 $2 0 1 if > out/v3/exh_$0_$1_$2.txt 2>&1'
echo ALLDONE > out/v3/done.txt
