# Real-Time Applications — Course Labs (2021)

[![build](https://github.com/apkuznetsov/realtime-apps-2021/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/apkuznetsov/realtime-apps-2021/actions/workflows/build.yml)
[![license](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)

Four lab assignments from the 2021 *Real-Time Applications* course at Samara
University: three QNX Neutrino labs and one Linux API lab of twelve problems.
All now build and run on plain Linux (and in CI): the graded QNX sources stay
frozen as `*_qnx.cc`, the bare-named sources are POSIX ports with the same
process/thread topology, and the Linux API lab ships one Makefile with
automated smoke checks.

[Русская версия](README-ru.md) · [Course archive, 2021 (RU)](docs/COURSE-2021-ru.md) · [Releases](https://github.com/apkuznetsov/realtime-apps-2021/releases)

## What's here

| Lab | Topic | 2021 original | Current build |
|-----|-------|---------------|---------------|
| `01-processes` | five cooperating processes, message passing | QNX channels & `MsgSend` (`m*_qnx.cc`) | POSIX mqueue port (`m*.cc`) |
| `02-threads` | unnamed semaphores, condition variable, join | pthreads (already portable) | same file, racy protocol fixed |
| `03-realtime-app` | named shared memory, real-time timers, trend log | QNX pulses & `SignalKill` (`m*_qnx.cc`) | POSIX timers + `sigwaitinfo` port |
| `04-api-problems` | 12 Linux API problems (procfs, signals, SysV shm, sockets, …) | Linux C | hardened, `make all && make smoke` |

## Quickstart

Requires Linux (procfs, SysV shm, POSIX mqueue), gcc/g++ and GNU make — or a
single container (macOS: OrbStack / Docker Desktop):

```bash
docker run --rm -v "$PWD":/src -w /src gcc:14 bash -c '
  for lab in 01-processes 02-threads 03-realtime-app 04-api-problems; do
    make -C "/src/$lab" all && make -C "/src/$lab" smoke
  done'
```

`make smoke` replays every scenario and prints a `PASS/FAIL` line per check
(the lab-3 smoke performs the full 57-second real-time run). CI runs the same
suite on every pull request and on pushes to `main`.

## Example — lab 1, five processes over mqueue

```text
$ cd 01-processes && ./bin/m1
P1 running with mq /rt2021_p1_113
P2 running with mq /rt2021_P2_114
P3 running with mq /rt2021_P3_115
P21 running
P21 sending request
P21 server responded with P1 mq = /rt2021_p1_113
P2 OK
P21 loaded
P21 OK
…
P1 OK
```

The topology is identical to the 2021 assignment; only the transport is ported:

```mermaid
graph TD
  P1["P1 (m1) — own mqueue; receives two 'loaded' messages, acks each"]
  P2["P2 (m2) — own mqueue"]
  P3["P3 (m2) — own mqueue"]
  P21["P21 (m3) — asks P2 for P1's queue, reports to P1"]
  P31["P31 (m3) — same via P3"]
  P1 -->|fork+execv| P2 --> P21
  P1 -->|fork+execv| P3 --> P31
  P21 -.mqueue.-> P1
  P31 -.mqueue.-> P1
  P21 -.request/reply.-> P2
  P31 -.request/reply.-> P3
```

## Example — lab 2, three threads, one string

The assignment mandates three synchronization methods: unnamed semaphores (M↔T1),
a condition variable (T1→T2) and join (M→T2). The original used one semaphore in
both directions — the poster could consume its own post, and the program deadlocked
under `-O2` (reproduced at the base revision). The port keeps all three methods with
two one-way semaphores; the run is stable 20/20 and clean under ThreadSanitizer:

```text
$ cd 02-threads && ./bin/lab2
M writing
T1 waiting M
T1 writing
T2 waiting T1
T2 writing
Text0, Text1, Text2.
M ending
```

## Lab 3 — real-time monitor

`p = F(t) = 1.5·(4.8/t − ln(1.5t)/4.8²)`. M1 publishes each value into the named
shared memory `/sharemap` every 0.05 s; M2 samples it every 0.2 s into
`03-realtime-app/bin/trend` as `<p>\t<t>\n`; at `T = 57 s` the timer notification
terminates both processes. Head of the trend file (actual run):

```text
inf	0.000000
36.078384	0.200000
18.033257	0.400000
13.103433	0.600000
```

```mermaid
graph LR
  M1["M1 (m1) — timer 0.05 s, publishes F(t)"] -->|"shm /sharemap"| M2["M2 (m2) — creates shm, samples every 0.2 s"]
  M2 -->|"sigqueue START_TIMER / START_READ"| M1
  M2 -->|"<p>\\t<t> lines"| trend[("bin/trend")]
```

## Lab 4 — Linux API problems

One binary per problem (`make -C 04-api-problems all`), every scenario checked by
`make smoke` (15 PASS keys, zero warnings at `-Wall -Wextra`):

| # | Problem | Binary |
|---|------|--------|
| 135 | load a `.so` at run time, call a function by name | `bin/solution-135` |
| 352 | find parent pid via procfs | `bin/solution-352` |
| 353 | count processes named `genenv` via procfs | `bin/solution-353` |
| 354 | pid chain to `init` via procfs | `bin/solution-354` |
| 356 | create a daemon | `bin/solution-356` |
| 461 | count `'0'` characters in a child utility's output | `bin/solution-461` |
| 463 | count `SIGUSR1`/`SIGUSR2`, report on `SIGTERM` | `bin/solution-463` |
| 464 | "correct" daemon, terminated by `SIGURG` | `bin/solution-464` |
| 465 | sum the first 100 ints of two SysV shm segments | `bin/solution-465` |
| 571 | host name → IPv4 addresses | `bin/solution-571` |
| 572 | UDP log service, stops on `OFF` | `bin/solution-572` |
| 573 | TCP server sorting characters in descending ASCII order | `bin/solution-573` |

## Course archive (2021)

Historical material, not current builds:

- The original Russian assignment write-up (verbatim, QNX-era, including the
  lab-2 protocol as it was submitted): [`docs/COURSE-2021-ru.md`](docs/COURSE-2021-ru.md),
  with an English translation: [`docs/COURSE-2021.md`](docs/COURSE-2021.md).
- Diagrams from the 2021 write-up: [`about/`](about/) — archived, may differ from
  today's port (e.g. lab 1 used QNX channels).
- Graded QNX executables (i386, `ldqnx.so.2`) and current x86_64 Linux builds:
  [release `qnx-2021`](https://github.com/apkuznetsov/realtime-apps-2021/releases/tag/qnx-2021).
- Frozen QNX sources: `01-processes/m*/m*_qnx.cc`, `03-realtime-app/m*/m*_qnx.cc`
  (`git log --follow` traces them to the original submissions).

## Development

Each lab builds with `make -C <lab> all` and verifies with `make -C <lab> smoke`
(one `PASS`/`FAIL` line per check; the exit code reflects the result). CI:
[`.github/workflows/build.yml`](.github/workflows/build.yml) — ubuntu-latest:
mount mqueue, build all four labs, run all smoke suites.

## License

Apache-2.0 — see [LICENSE](LICENSE) and [NOTICE](NOTICE). Coursework written in 2021, modernized in
December 2026 (ports, fixes, build and CI by the same author).
