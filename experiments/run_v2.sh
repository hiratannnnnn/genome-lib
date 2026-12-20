#!/bin/bash
# Re-validate with merge_three_runs + limited_discrepancy (findings 6.3) on
# every earlier random family and on more hurdles.  Each instance and its
# exact d go to out/cases/ (RID_DUMP) for cheap re-checks of later variants.
cd ~/genome-lib
ulimit -v 8000000
export RID_THREE=1 RID_LDS=1
val() { name=$1; shift; RID_DUMP=out/cases/$name.txt nice -n 10 ./bin/rid_validate "$@" > out/v2/$name.txt 2>&1; }
val g1_4_3 1 500 4 3 21 &
val g1_4_5 1 300 4 5 22 &
val g1_5_4 1 200 5 4 23 &
val g1_5_6b 1 100 5 6 41 &
val g1_6_4 1 100 6 4 51 &
val g1_6_6 1 60 6 6 52 &
( nice -n 10 ./bin/rid_fortress 300 2 3 2 > out/v2/fort_3_2.txt 2>&1
  nice -n 10 ./bin/rid_fortress 200 2 5 3 > out/v2/fort_5_2.txt 2>&1
  nice -n 10 ./bin/rid_fortress 60 3 3 4 > out/v2/fort_3_3.txt 2>&1 ) &
( val g0_9_7 0 500 9 7 24; val g0_12_10 0 300 12 10 25; val g2_8_3 2 500 8 3 26 ) &
wait
echo ALLDONE > out/v2/done.txt
