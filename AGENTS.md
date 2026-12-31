# Agent conventions (realtime-apps-2021)

Learning repo, "Real-time Applications" course (2021): labs 01–03 (original QNX
sources kept frozen as `*_qnx.cc`; POSIX ports in the bare-named files, buildable
and runnable on Linux) + 12 Linux API problems (04). Build requires a Linux
environment (procfs, SysV shm, POSIX mqueue); on macOS use a container.

## Verification command — run literally, from the repository root

```bash
export GATE_DIR=/path/to/agent/gate            # holds check.sh / baseline.sh (not part of the repo)
docker run --rm -v "$PWD":/src -v "$GATE_DIR":/gate:ro -w /src gcc:14 bash /gate/check.sh <package-number>
```

Until `check.sh` exists in `$GATE_DIR`, the same invocation runs
`bash /gate/baseline.sh`.

Plain user build (no gate scripts), also from the repository root:

```bash
for lab in 01-processes 02-threads 03-realtime-app 04-api-problems; do
  docker run --rm -v "$PWD":/src -w /src gcc:14 make -C "/src/$lab" all
done
```

## Do not load into agent context

- `about/*.png` — screenshots, inspect by name only
- `**/x86/o/`, `**/x86/o-g/` — QNX ELF artifacts (kept in GitHub Release, ignored by git)
- `.git/` file-by-file — use `git log`/`git show` plumbing output instead
