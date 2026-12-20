#!/bin/bash
# Remaining Sect. 6.1 sets with search budget 50: at n = 200 one search node
# costs ~0.3 s, so the default 20000 nodes can take hours on the ~2% of pairs
# that Algorithm 3 does not certify (findings_rid.md 7).
cd ~/genome-lib
ulimit -v 8000000
export RID_BUDGET=50
for x in 30:50 40:10 50:20 50:30 50:40 50:50; do echo "${x%:*} ${x#*:}"; done |
  xargs -P 3 -L 1 sh -c 'nice -n 10 ./bin/rid_sect6 $0 $1 100 $(( $0 * 100 + $1 )) > out/sect6/O$0_S$1.txt 2> out/sect6/O$0_S$1.log'
echo ALLDONE > out/sect6/done.txt
