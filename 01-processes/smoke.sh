#!/bin/bash
# Smoke for lab 1 (POSIX port): 5 runs of the process tree; every run must
# print the full message set with in-process causal order and leave no
# queues behind.
set -u
cd "$(dirname "$0")"

NEED=("P1 running" "P2 running" "P3 running" "P21 sending request" "P31 sending request" "P21 loaded" "P31 loaded" "P2 OK" "P3 OK" "P21 OK" "P31 OK" "P1 OK")

line_no() { grep -n -m1 -- "$1" /tmp/m1_out 2>/dev/null | cut -d: -f1; }

for run in 1 2 3 4 5; do
    # pre-clean (stateless): leftovers from a crashed previous run (unlink via mqueuefs)
    rm -f /dev/mqueue/rt2021_* 2>/dev/null
    timeout 10 bin/m1 > /tmp/m1_out 2>&1; rc=$?
    if [ $rc -ne 0 ]; then
        echo "FAIL s-01 :: run $run rc=$rc"; tail -5 /tmp/m1_out; exit 1
    fi
    for s in "${NEED[@]}"; do
        grep -q -- "$s" /tmp/m1_out || { echo "FAIL s-01 :: run $run missing [$s]"; cat /tmp/m1_out; exit 1; }
    done
    # in-process causal pairs (same writer => line order is meaningful)
    a=$(line_no "P21 loaded"); b=$(line_no "P21 OK")
    [ -n "$a" ] && [ -n "$b" ] && [ "$a" -lt "$b" ] || { echo "FAIL s-01 :: P21 loaded/OK order"; exit 1; }
    a=$(line_no "P31 loaded"); b=$(line_no "P31 OK")
    [ -n "$a" ] && [ -n "$b" ] && [ "$a" -lt "$b" ] || { echo "FAIL s-01 :: P31 loaded/OK order"; exit 1; }
    a=$(line_no "P1 running"); b=$(line_no "P1 OK")
    [ -n "$a" ] && [ -n "$b" ] && [ "$a" -lt "$b" ] || { echo "FAIL s-01 :: P1 running/OK order"; exit 1; }
    # no queues leaked
    if ls /dev/mqueue/ 2>/dev/null | grep -q '^rt2021_'; then
        echo "FAIL s-01 :: run $run leaked queues: $(ls /dev/mqueue/ | grep '^rt2021_' | tr '\n' ' ')"; exit 1
    fi
done
echo "PASS s-01 :: 5/5 runs, message set + causal order + no queue leaks"
exit 0
