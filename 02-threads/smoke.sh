#!/bin/bash
# Smoke for lab 2: 20 consecutive stable runs.
set -u
cd "$(dirname "$0")"
for i in $(seq 20); do
    out=$(timeout 5 bin/lab2 2>&1); rc=$?
    if [ $rc -ne 0 ] || ! grep -qx 'Text0, Text1, Text2.' <<<"$out"; then
        echo "FAIL s-02 :: run $i rc=$rc tail=[$(tail -1 <<<"$out")]"
        exit 1
    fi
done
echo "PASS s-02 :: 20/20 stable 'Text0, Text1, Text2.'"
exit 0
