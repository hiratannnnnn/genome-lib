#!/bin/bash
# Re-check the saved exact cases with the branch and bound on (default) and
# off (RID_BOUND=0): misses and time (findings_rid.md 8.5).
cd "$(dirname "$0")/.." || exit 1
ulimit -v 8000000
for f in out/cases/*.txt; do
  b=$(basename "$f" .txt)
  [ -s "$f" ] || continue
  nice -n 10 ./bin/rid_recheck "$f" > "out/bb/${b}_on.txt" 2>&1 &
  RID_BOUND=0 nice -n 10 ./bin/rid_recheck "$f" > "out/bb/${b}_off.txt" 2>&1 &
  while [ "$(jobs -r | wc -l)" -ge 6 ]; do sleep 5; done
done
wait
touch out/bb/done.txt
