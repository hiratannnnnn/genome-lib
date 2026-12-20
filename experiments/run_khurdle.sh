#!/bin/bash
# Motif combinations of miss A with four and five motifs (findings_rid.md 8.5).
cd "$(dirname "$0")/../bin" || exit 1
ulimit -v 8000000
for t in 1231 1232 1233 1123 1223 1323 2123 3123 12312 12323 11223; do
  nice -n 10 ./rid_khurdle "$t" 22 6 > "../out/khurdle/$t.txt" 2>&1 &
  while [ "$(jobs -r | wc -l)" -ge 6 ]; do sleep 5; done
done
wait
touch ../out/khurdle/done.txt
