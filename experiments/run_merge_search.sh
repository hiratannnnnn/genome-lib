#!/bin/bash
# Do three-run merges suffice?  Look for instances where a greedy with up to
# four-run merges (mode 5) beats the library defaults.  The first job is a
# control: the earlier options vs three-run greedy must rediscover example A.
cd ~/genome-lib
ulimit -v 4000000
ms() { name=$1; shift; nice -n 10 ./bin/rid_merge_search "$@" > out/ms/$name.txt 2>&1; }
RID_THREE=0 RID_LDS=0 ms control_5_6 1 300 5 6 31 4 &
ms h5_k6 1 300 5 6 61 5 &
ms h5_k8 1 300 5 8 62 5 &
ms h6_k6 1 200 6 6 63 5 &
ms h6_k8 1 200 6 8 64 5 &
ms h7_k8 1 150 7 8 65 5 &
ms h7_k10 1 150 7 10 66 5 &
wait
echo ALLDONE > out/ms/done.txt
