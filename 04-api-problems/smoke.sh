#!/bin/bash
# Smoke verification for 04-api-problems. Run from this directory (make smoke).
# Emits "PASS|FAIL s-<num> :: detail" lines + summary; exit 1 on any FAIL.
set -u
cd "$(dirname "$0")"
B=bin
R=$(mktemp)
: > "$R"
ok()  { echo "PASS $1 :: ${2:-}" >> "$R"; }
bad() { echo "FAIL $1 :: ${2:-}" >> "$R"; }
command -v timeout >/dev/null || timeout() { shift; "$@"; }

# pre-clean (stateless): leftover smoke processes / SysV segments from earlier runs
pkill -f '(^|/)bin/solution-' 2>/dev/null || true
if command -v ipcrm >/dev/null; then
    ipcs -m 2>/dev/null | awk 'NR>3 {print $2}' | xargs -r -n1 ipcrm -m 2>/dev/null || true
fi
sleep 0.2

# 352 ppid via procfs
out=$(timeout 5 "$B/solution-352" 2>&1); rc=$?
[[ "$out" =~ ^[0-9]+$ && $rc -eq 0 ]] && ok s-352 "ppid=$out" || bad s-352 "[$out] rc=$rc"

# 353 count processes named genenv
out=$(timeout 5 "$B/solution-353" 2>&1); rc=$?
[[ "$out" =~ ^[0-9]+$ && $rc -eq 0 ]] && ok s-353 "count=$out" || bad s-353 "[$out] rc=$rc"

# 354 walk to init
out=$(timeout 5 "$B/solution-354" 1 2>&1); rc=$?
[ "$out" = "1" ] && ok s-354 "pid1" || bad s-354 "[$out] rc=$rc"
chain=$(timeout 5 "$B/solution-354" "$$" 2>&1 | tail -1)
[ "$chain" = "1" ] && ok s-354b "chain->1" || bad s-354b "tail=[$chain]"

# 356 create daemon: must print pid (stdout survives daemonization)
out=$(timeout 5 "$B/solution-356" 2>&1); pid=$(echo "$out" | tr -dc 0-9)
if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then ok s-356 "alive pid=$pid"; kill "$pid" 2>/dev/null
else bad s-356 "out=[$out]"; fi

# 461 count '0' in utility output (fixture prints six zeros)
printf '#!/bin/sh\nprintf "0a0b0\\n000\\n"\n' > /tmp/someprog; chmod +x /tmp/someprog
out=$(timeout 5 "$B/solution-461" /tmp/someprog x 2>&1)
[ "$out" = "6" ] && ok s-461 "zeros=6" || bad s-461 "got=[$out] expect=6"

# 463 count SIGUSR1/SIGUSR2, print on SIGTERM.
# NOTE: standard (non-RT) signals coalesce while pending — sends are spaced
# so each delivery is separate; rapid back-to-back kill() is a kernel race,
# not a program defect.
out=$( { "$B/solution-463" & p=$!; sleep 0.3; kill -USR1 $p; sleep 0.15; kill -USR1 $p; sleep 0.15; kill -USR2 $p; sleep 0.15; kill -TERM $p; wait $p; } 2>&1 )
[ "$out" = "2 1" ] && ok s-463 "2 1" || bad s-463 "got=[$out]"

# 464 daemon terminated by SIGURG
p=$(timeout 3 "$B/solution-464" 2>/dev/null | head -1 | tr -dc 0-9)
if [ -n "$p" ]; then
    sleep 0.3
    if command -v ps >/dev/null 2>&1; then
        pcpu=$(ps -o pcpu= -p "$p" 2>/dev/null | tr -d ' '); pint=${pcpu%.*}; pint=${pint:-0}
        [ "$pint" -lt 5 ] && ok n-464cpu "pcpu=$pcpu (idle daemon, no spin)" || bad n-464cpu "pcpu=$pcpu (CPU spin)"
    else ok n-464cpu "ps absent in image — skipped"; fi
    kill -URG "$p" 2>/dev/null; sleep 0.3
    if kill -0 "$p" 2>/dev/null; then bad s-464 "pid=$p survived SIGURG"; kill -9 "$p" 2>/dev/null
    else ok s-464 "pid=$p exited on SIGURG"; fi
else bad s-464 "no pid printed"; bad n-464cpu "no daemon pid"; fi

# 461 negative: no args must print usage and exit non-zero (not crash)
out=$(timeout 3 "$B/solution-461" 2>&1); rc=$?
if [ $rc -ne 0 ] && [ $rc -lt 128 ]; then ok n-461 "usage rc=$rc"
else bad n-461 "rc=$rc out=[$out]"; fi

# 465 shared memory sums (fixture: arr1[i]=10+i, arr2[i]=100+i -> s[i]=110+2i)
cc() { gcc -O2 "$1" -o "$2" 2>/dev/null; }
mkdir -p bin/.tmp
cat > bin/.tmp/mkseg.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
int main(int argc, char **argv) {
    int id = shmget(atoi(argv[1]), 1000, IPC_CREAT | 0666);
    int *a = shmat(id, 0, 0);
    for (int i = 0; i < 110; i++) a[i] = atoi(argv[2]) + i;
    return 0;
}
EOF
cat > bin/.tmp/rdseg.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
int main(int argc, char **argv) {
    int id = shmget(atoi(argv[1]), 1000, 0666);
    int *a = shmat(id, 0, 0);
    printf("%d %d %d\n", a[0], a[99], a[100]);
    return 0;
}
EOF
cat > bin/.tmp/rmseg.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
int main(int argc, char **argv) {
    int id = shmget(atoi(argv[1]), 1000, 0666);
    if (id == -1) return 0;
    return shmctl(id, IPC_RMID, 0) == 0 ? 0 : 1;
}
EOF
if cc bin/.tmp/mkseg.c bin/.tmp/mkseg && cc bin/.tmp/rdseg.c bin/.tmp/rdseg \
   && cc bin/.tmp/rmseg.c bin/.tmp/rmseg; then
    [ -f bin/.tmp/lastkey ] && bin/.tmp/rmseg "$(cat bin/.tmp/lastkey)" 2>/dev/null
    bin/.tmp/rmseg 1234 2>/dev/null; bin/.tmp/rmseg 5678 2>/dev/null
fi
if cc bin/.tmp/mkseg.c bin/.tmp/mkseg && cc bin/.tmp/rdseg.c bin/.tmp/rdseg \
   && bin/.tmp/mkseg 1234 10 && bin/.tmp/mkseg 5678 100; then
    out=$(timeout 5 "$B/solution-465" 1234 5678 2>&1)
    if [[ "$out" =~ ^[0-9]+$ ]] && bin/.tmp/rdseg "$out" > bin/.tmp/rd 2>/dev/null; then
        echo "$out" > bin/.tmp/lastkey
        read a b c < bin/.tmp/rd
        # P4 semantics fix: exactly 100 sums -> index 100 of a fresh segment stays 0
        [ "$a" = "110" ] && [ "$b" = "308" ] && [ "$c" = "0" ] \
            && ok s-465 "key=$out s0=$a s99=$b s100=$c (100 sums)" \
            || bad s-465 "s0=$a s99=$b s100=$c"
        bin/.tmp/rmseg "$out" 2>/dev/null
    else bad s-465 "out=[$out]"; fi
else bad s-465 "fixtures build failed"; fi

# 135 runtime linking
cat > bin/.tmp/lib.c <<'EOF'
int someSecretFunctionPrototype(int x) { return x * 2; }
EOF
gcc -O2 -fPIC -shared bin/.tmp/lib.c -o bin/.tmp/libShared.so 2>/dev/null
out=$(timeout 5 "$B/solution-135" bin/.tmp/libShared.so someSecretFunctionPrototype 8 2>&1)
[ "$out" = "16" ] && ok s-135 "dlopen->16" || bad s-135 "got=[$out]"

# 571 host resolver — IPv4-only output after getaddrinfo migration
out=$(timeout 5 "$B/solution-571" localhost 2>&1)
if [[ "$out" == *127.0.0.1* ]] && ! grep -qvE '^([0-9]{1,3}\.){3}[0-9]{1,3}$' <<<"$out"; then ok s-571 "ipv4-only"
else bad s-571 "[$out]"; fi

# 572 UDP log service
"$B/solution-572" 22476 > /tmp/udp.out 2>&1 & sp=$!
sleep 0.4
{ exec 3>/dev/udp/127.0.0.1/22476; printf 'foo\n' >&3; sleep 0.2; printf 'bar\n' >&3; sleep 0.2; printf 'OFF\n' >&3; exec 3>&-; } 2>/dev/null
sleep 0.5; kill $sp 2>/dev/null; wait $sp 2>/dev/null
if grep -q '^foo$' /tmp/udp.out && grep -q '^bar$' /tmp/udp.out; then ok s-572 "foo/bar echoed, OFF exit"
else bad s-572 "out=[$(tr '\n' '|' < /tmp/udp.out)]"; fi

# 573 TCP string sorter (descending, per problem statement)
"$B/solution-573" 13555 > /dev/null 2>&1 & sp=$!
sleep 0.4
if { exec 3<>/dev/tcp/127.0.0.1/13555; printf 'abd\0' >&3; IFS= read -r -t 5 -d '' resp <&3; printf 'resp=%s\n' "$resp" > /tmp/tcp.out; printf 'OFF\0' >&3; exec 3>&-; } 2>/dev/null; then
    sleep 0.5; grep -q '^resp=dba$' /tmp/tcp.out && ok s-573 "abd->dba (descending)" || bad s-573 "$(cat /tmp/tcp.out 2>/dev/null)"
else bad s-573 "connect failed"; fi
kill $sp 2>/dev/null; wait $sp 2>/dev/null

cat "$R"
P=$(grep -c '^PASS' "$R"); F=$(grep -c '^FAIL' "$R")
echo "SUMMARY 04 :: PASS=$P FAIL=$F"
[ "$F" -eq 0 ]
