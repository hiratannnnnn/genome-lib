#!/bin/bash
# Siqueira et al. (2024) Sect. 6.1, RID group: 25 sets (O, |Sigma| in
# 10..50) of 100 pairs, n = 200.  3 sets at a time.
cd ~/genome-lib
ulimit -v 8000000
for o in 10 20 30 40 50; do for a in 10 20 30 40 50; do echo "$o $a"; done; done |
  xargs -P 3 -L 1 sh -c 'nice -n 10 ./bin/rid_sect6 $0 $1 100 $(( $0 * 100 + $1 )) > out/sect6/O$0_S$1.txt 2> out/sect6/O$0_S$1.log'
echo ALLDONE > out/sect6/done.txt
