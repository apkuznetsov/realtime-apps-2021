# Приложения реального времени — лабораторные курса (2021)

[![build](https://github.com/apkuznetsov/realtime-apps-2021/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/apkuznetsov/realtime-apps-2021/actions/workflows/build.yml)
[![license](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)

Четыре лабораторные работы курса «Приложения реального времени» (2021,
Самарский университет): три решались на QNX Neutrino, четвёртая — двенадцать
задач по Linux API. Все доведены до рабочего состояния под обычным Linux
(и в CI): зачётные QNX-исходники заморожены как `*_qnx.cc`, файлы без суффикса
`_qnx` — POSIX-порты с той же топологией процессов и нитей; лабораторная с задачами по
Linux API собрана единым Makefile и снабжена автоматическими проверками.

[English version](README.md) · [Архив курса, 2021](docs/COURSE-2021-ru.md) · [Релизы](https://github.com/apkuznetsov/realtime-apps-2021/releases)

## Что здесь

| Лабораторная | Тема | Оригинал 2021 | Текущая сборка |
|--------------|------|---------------|----------------|
| `01-processes` | пять взаимодействующих процессов, обмен сообщениями | каналы QNX и `MsgSend` (`m*_qnx.cc`) | POSIX-порт на mqueue (`m*.cc`) |
| `02-threads` | безымянные семафоры, условная переменная, присоединение | pthreads (переносимые) | тот же файл, исправлена гонка протокола |
| `03-realtime-app` | именованная общая память, таймеры реального времени, журнал тренда | импульсы QNX и `SignalKill` (`m*_qnx.cc`) | POSIX-таймеры + `sigwaitinfo` |
| `04-api-problems` | 12 задач по Linux API (procfs, сигналы, SysV shm, сокеты, …) | C для Linux | исправлены дефекты, `make all && make smoke` |

## Быстрый старт

Потребуются Linux (procfs, SysV shm, POSIX mqueue), gcc/g++ и GNU make — либо один
контейнер (macOS: OrbStack / Docker Desktop):

```bash
docker run --rm -v "$PWD":/src -w /src gcc:14 bash -c '
  for lab in 01-processes 02-threads 03-realtime-app 04-api-problems; do
    make -C "/src/$lab" all && make -C "/src/$lab" smoke
  done'
```

`make smoke` воспроизводит все сценарии и печатает строку `PASS`/`FAIL` на каждую проверку
(смоук третьей лабораторной — полный 57-секундный прогон). CI повторяет те же
проверки при каждом pull request и push в `main`.

## Пример — лабораторная 1: пять процессов поверх mqueue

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

Топология совпадает с заданием 2021 года; перенесён только транспорт:

```mermaid
graph TD
  P1["P1 (m1) — своя mqueue; принимает два сообщения «loaded», отвечает каждому"]
  P2["P2 (m2) — своя mqueue"]
  P3["P3 (m2) — своя mqueue"]
  P21["P21 (m3) — запрашивает у P2 очередь P1, отчитывается перед P1"]
  P31["P31 (m3) — то же через P3"]
  P1 -->|fork+execv| P2 --> P21
  P1 -->|fork+execv| P3 --> P31
  P21 -.mqueue.-> P1
  P31 -.mqueue.-> P1
  P21 -.запрос/ответ.-> P2
  P31 -.запрос/ответ.-> P3
```

## Пример — лабораторная 2: три нити пишут одну строку

Задание требует три метода синхронизации: безымянные семафоры (M↔T1), условную
переменную (T1→T2) и присоединение (M→T2). В оригинале один семафор работал в обе
стороны: поток мог принять собственный пост, и при `-O2` программа зависала
(воспроизведено на базовой ревизии). В порте все три метода сохранены — два
односторонних семафора, условная переменная — как в задании (T1→T2); 20/20 устойчивых прогонов,
без замечаний ThreadSanitizer:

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

## Лабораторная 3 — монитор реального времени

`p = F(t) = 1.5·(4.8/t − ln(1.5t)/4.8²)`. M1 публикует значение в именованную
общую память `/sharemap` каждые 0.05 с; M2 опрашивает её каждые 0.2 с и пишет в
`03-realtime-app/bin/trend` строки вида `<p>\t<t>\n`; по достижении `T = 57 с`
уведомление таймера завершает оба процесса. Начало тренда (реальный прогон):

```text
inf	0.000000
36.078384	0.200000
18.033257	0.400000
13.103433	0.600000
```

```mermaid
graph LR
  M1["M1 (m1) — таймер 0.05 с, публикует F(t)"] -->|"shm /sharemap"| M2["M2 (m2) — создаёт shm, опрашивает каждые 0.2 с"]
  M2 -->|"sigqueue START_TIMER / START_READ"| M1
  M2 -->|"<p>\\t<t>"| trend[("bin/trend")]
```

## Лабораторная 4 — задачи по API

Один исполняемый файл на задачу (`make -C 04-api-problems all`), все сценарии
проверяются командой `make smoke` (15 ключей PASS, ноль предупреждений при `-Wall -Wextra`):

| № | Задача | Исполняемый файл |
|---|--------|--------|
| 135 | загрузить `.so` во время выполнения, вызвать функцию по имени | `bin/solution-135` |
| 352 | найти родительский pid через procfs | `bin/solution-352` |
| 353 | посчитать процессы с именем `genenv` через procfs | `bin/solution-353` |
| 354 | цепочка pid-ов до `init` через procfs | `bin/solution-354` |
| 356 | создать демон | `bin/solution-356` |
| 461 | посчитать символы `'0'` в выводе дочерней утилиты | `bin/solution-461` |
| 463 | считать `SIGUSR1`/`SIGUSR2`, отчёт по `SIGTERM` | `bin/solution-463` |
| 464 | «правильный» демон, завершается по `SIGURG` | `bin/solution-464` |
| 465 | просуммировать первые 100 значений int в двух сегментах SysV shm | `bin/solution-465` |
| 571 | имя хоста → IPv4-адреса | `bin/solution-571` |
| 572 | UDP-сервер логов, остановка по `OFF` | `bin/solution-572` |
| 573 | TCP-сервер, сортировка символов по убыванию кодов ASCII | `bin/solution-573` |

## Архив курса (2021)

Исторические материалы — не артефакты текущей сборки:

- Исходный текст заданий (RU, дословно, эпоха QNX; включает и исходную
  формулировку протокола лабораторной 2): [`docs/COURSE-2021-ru.md`](docs/COURSE-2021-ru.md),
  английский перевод: [`docs/COURSE-2021.md`](docs/COURSE-2021.md).
- Диаграммы из зачётной записи 2021 года: [`about/`](about/) — архив, могут
  расходиться с сегодняшним портом (например, в лабораторной 1 изображены каналы QNX).
- Зачётные QNX-исполняемые файлы (i386, `ldqnx.so.2`) и текущие x86_64
  Linux-сборки: [релиз `qnx-2021`](https://github.com/apkuznetsov/realtime-apps-2021/releases/tag/qnx-2021).
- Замороженные QNX-исходники: `01-processes/m*/m*_qnx.cc`,
  `03-realtime-app/m*/m*_qnx.cc` (`git log --follow` прослеживает историю до исходных сдач).

## Разработка

Каждая лабораторная собирается `make -C <lab> all` и проверяется
`make -C <lab> smoke` (строка `PASS`/`FAIL` на каждую проверку; код возврата —
итог). CI: [`.github/workflows/build.yml`](.github/workflows/build.yml) —
ubuntu-latest: монтирование mqueue, сборка четырёх лабораторных, все наборы
smoke-проверок.

## Лицензия

Apache-2.0 — см. [LICENSE](LICENSE) и [NOTICE](NOTICE). Учебные работы написаны в 2021 году,
осовременивание (порты, исправления, сборка, CI) — декабрь 2026, тот же автор.
