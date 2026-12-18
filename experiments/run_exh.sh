#!/bin/bash
# Run from anywhere; uses ~/genome-lib/bin and writes ~/genome-lib/out.
# Extended exhaustive validation (handoff 3.): c=6 with 2 exclusive, c=5 with 3.
cd ~/genome-lib
ulimit -v 4000000
run() { name=$1; shift; nice -n 10 ./bin/rid_exhaustive_improved "$@" 0 1 if > out/$name.txt 2>&1; }
run exh_6_2_0 6 2 0 &
run exh_6_1_1 6 1 1 &
run exh_6_0_2 6 0 2 &
run exh_5_3_0 5 3 0 &
run exh_5_2_1 5 2 1 &
run exh_5_1_2 5 1 2 &
run exh_5_0_3 5 0 3 &
wait
echo ALLDONE > out/exh_done.txt
