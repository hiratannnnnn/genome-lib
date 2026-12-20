#!/bin/bash
# Pairs-and-one-triple hypothesis (findings_rid.md 8.5): with k motifs,
# k odd should need a three-run move and k even should not.
cd "$(dirname "$0")/../bin" || exit 1
ulimit -v 8000000
inst() { local L; L=$(./rid_khurdle "$1" 0 3 | head -1); S=$(echo "$L" | sed 's/.*S=\(.*\) P=.*/\1/'); P=$(echo "$L" | sed 's/.*P=//'); }
run() {  # types mode bound
  inst "$1"; nice -n 10 ./rid_optmoves "$S" "$P" "$2" "$3" > "../out/khurdle/feas_$1_m$2_b$3.txt" 2>&1
}
run 12312 3 20 &
run 12323 3 20 &
run 123123 3 24 &
run 123123 4 24 &
run 121212 3 24 &
wait
inst 123123; nice -n 10 ./rid_khurdle 123123 0 3 > ../out/khurdle/123123.txt 2>&1
inst 121212; nice -n 10 ./rid_khurdle 121212 0 3 > ../out/khurdle/121212.txt 2>&1
touch ../out/khurdle/done2.txt
