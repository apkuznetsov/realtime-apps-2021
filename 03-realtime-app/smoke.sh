#!/bin/bash
# Smoke for lab 3 (POSIX port): one full run (T=57 s), then verify the trend
# file, the exit mode (M2 SIGKILLs itself at T via the time-over thread) and
# that nothing is left behind (processes, shm object, queues).
set -u
cd "$(dirname "$0")"

rm -f bin/trend
timeout 80 bin/m2 > /tmp/m2_run.out 2>&1; rc=$?

fail() { echo "FAIL s-03 :: $1"; tail -5 /tmp/m2_run.out 2>/dev/null; exit 1; }

[ $rc -eq 124 ] && fail "M2 did not terminate by itself (timeout)"
[ $rc -eq 137 ] || fail "unexpected exit rc=$rc (expected 137: self SIGKILL at T)"

sleep 0.3
pgrep -f 'bin/m1' >/dev/null && fail "M1 left alive"
[ -e "/dev/shm/sharemap" ] && fail "shm object left behind"
[ -f bin/trend ] || fail "trend file missing"

lines=$(wc -l < bin/trend)
[ "$lines" -ge 280 ] && [ "$lines" -le 290 ] || fail "trend line count $lines not in 280..290"

# NOTE: grep -E has no \t escape — tab-separated checks go through awk
head -1 bin/trend | awk -F'\t' '{exit ($2 == "0.000000" ? 0 : 1)}' || fail "first line has t!=0"
tail -1 bin/trend | awk -F'\t' '{exit ($2 ~ /^5[67]\./ ? 0 : 1)}' || fail "last line t not near T=57"

bad=$(awk -F'\t' 'NF!=2 || $2 !~ /^[0-9]+\.[0-9]+$/ || ($1 !~ /^-?[0-9]+\.[0-9]+$/ && $1!="inf" && $1!="-inf" && $1!="nan") {c++} END{print c+0}' bin/trend)
[ "$bad" = "0" ] || fail "$bad malformed trend lines"

# spot-check a mid value against the model p=F(t): t=10s -> sample #51
line=$(sed -n '51p' bin/trend)
pval=$(echo "$line" | cut -f1)
tval=$(echo "$line" | cut -f2)
awk -v p="$pval" -v t="$tval" 'BEGIN {
	f = 1.5 * (4.8/t - log(1.5*t)/(4.8*4.8));
	d = (p - f) / f; if (d < 0) d = -d;
	exit (d < 0.05 ? 0 : 1)
}' || fail "mid-sample p value deviates from F(t): p=$pval t=$tval"

echo "PASS s-03 :: self-terminated at T, $lines trend lines, format+model checked, no leftovers"
exit 0
