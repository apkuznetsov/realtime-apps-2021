# Real-Time Applications — Course Assignments (2021)

> **Course archive (2021).** Faithful English translation of the original Russian
> assignment write-up ([COURSE-2021-ru.md](COURSE-2021-ru.md)); the section set
> mirrors the original. Wording, placeholders and typographic quirks of the 2021
> source are preserved, not "fixed" — see Translator's notes at the end. The
> current implementation is described in [../README.md](../README.md). Historical
> binary artifacts are in the [qnx-2021 release](https://github.com/apkuznetsov/realtime-apps-2021/releases/tag/qnx-2021).

1. [Launching and organizing the interaction of concurrent processes](#lab1)
2. [Launching and synchronizing threads](#lab2)
3. [Working with named memory and a real-time service](#lab3)
4. [API problems](#lab4)

## 1. Launching and organizing the interaction of concurrent processes <a name="lab1"></a>

### Assignment
Develop an application consisting of five interacting processes. Three software
modules must be written — M1, M2, M3. Based on module M1, a startup process
P1(M1) is launched from the shell.

Process P1 creates its own channel and, using the spawn*() family of functions,
launches processes P2(M2) and P3(M2), passing them the chid of its channel as an
argument, then enters the message-receiving state on its own channel.

Process P2 creates its own channel and, using the spawn*() family of functions,
launches process P4(M3), passing it the chid of its channel as an argument, then
enters the message-receiving state on the channel it has created.

Process P3 creates its own channel and, using the spawn*() family of functions,
launches process P5(M3), passing it the chid of its channel as an argument, then
enters the message-receiving state on the channel it has created.

Process P?(M3) establishes a connection with the channel of its parent process
P?(M2) and sends a request to obtain the pid of process P1 and the chid of its
channel; then, after receiving the reply (pid and chid), it establishes a
connection with the channel of process P1 and sends it the message "P? loaded".
After receiving the reply it prints "P? OK" to the screen and terminates.

Process P?(M2), after answering the request of process P?(M3), prints "P? OK" to
the terminal and terminates.

Process P1, upon receiving a message from process P1 or P5, prints it to the
screen and sends a reply. After interacting with P1 and P5, process P1 prints
"P1 OK" to the screen and terminates.

### Execution order of the application
The startup process P1 is launched in a terminal of the target QNX system
installed on a virtual machine. Process P1 creates a channel. Then, from
process P1, child processes P2 and P3 are launched with the spawnl() function
without blocking the execution of the parent process P1. When P2 and P3 are
launched, the chid of process P1 is passed into these child processes. Process
P1 waits for messages from processes P21 and P31; P1 enters the
message-waiting state with the MsgReceive() function, and upon receiving a
message it reports the receipt with the MsgReply() function. After receiving
messages from P21 and P31, process P1 terminates.

Process P2 creates a channel, then creates child process P21 and passes it the
id of the channel it has created.

Process P21 creates a channel, then establishes a connection with the channel of
its parent process — process P2 — with the ConnectAttach() function and sends a
message with the MsgSend() function. Process P21 stays blocked until it receives
a receipt confirmation from process P2. Process P2, upon receiving a message
with the MsgReceive() function from P21, sends a reply with the MsgReply()
function containing the pid and chid of process P1. After receiving the reply,
process P21 unblocks, process P2 prints the message "P2 OK" to the console and
terminates.

After that, process P21 establishes a connection with the channel of process P1
and sends the message "P21 loaded". After receiving the reply from process P1,
process P21 prints the message "P21 OK" and terminates.

The execution order of process P3 is analogous to process P2 (process P3 creates
its own child process P31 and so on).

Process P1, upon receiving messages from processes P21 and P31, sends a reply
message. Then it prints "P1 OK" to the terminal and terminates.

Process P1 corresponds to module M1, processes P2 and P3 — module M2,
processes P21 and P31 — module M3.

![](../about/01-processes.png)

## 2. Launching and synchronizing threads <a name="lab2"></a>

### Assignment
Goal of the work: learn the thread launch and synchronization functions used
when developing multithreaded applications in the QNX RTOS.

Develop an application consisting of one process with three launched threads:
M(main), T1(F1), T2(F2).

The function main() acts as the thread M(main). The threads T1(F1) and T2(F2)
are launched by the thread M(main) based on the functions F1() and F2()
respectively. All three threads, working in parallel, must jointly build up,
dynamically, a text of the form: "Text0, Text1, Text2.\n".

When developing the application, the following synchronization methods must be
applied: unnamed semaphores, condition variables, join. All synchronization
methods must be used even if their use looks somewhat artificial.

### Execution order of the application
First the thread M(main) launches the thread T1(F1), and then T2(F2),
passing them the pointer to the jointly built text as the parameter.

Then the thread M(main), writing the text letter by letter, forms its
own part of the text: "Text0, ".

After the threads have built the whole text, the thread M(main) prints it and
finishes its work.

The launched thread T1(F1) must add its own part of the text to the built text
in the same way: "Text1, ".

After the thread T1(F1) finishes writing its part of the text ("соей" in the
source — sic, for "своей"), the thread T2(F2) waits for its own part of the text
"Text2.\n " to be written into the buffer, after which it finishes its work.

The order of progression of threads M and T1 is coordinated with a semaphore.
The order of progression of T1 and T2 is coordinated with a condition variable:
the thread T2 does not enter its characters into the string until T1 has
entered its characters. The thread M waits until the semaphore value reaches
one: after T1 has entered its characters, the semaphore value increases. The
thread M is joined (attached) to the thread T2.

An empty loop of 1000 iterations was used to imitate the time of writing one
character into the text.

![](../about/02-threads.png)

## 3. Working with named memory and a real-time service <a name="lab3"></a>

### Assignment and execution order of the application

![](../about/03-realtime-app-1.png)

Develop a real-time application (RTA) that monitors the state of an abstract
physical object Op, p — the parameter of the object changing over time. The
object Op is monitored over the relative time interval t∈[0,T]. Zero is taken
to be the moment of the start of the normal operation of the RTA after it is
loaded into the computing environment. During monitoring the RTA writes a trend
file of the parameter p to an external ("вшенем" in the source — sic) medium.
Exactly at the time moment T the software system must finish its work.

The change of the parameter p over time is modeled by the function p=F(t),
where t∈[0,T] is the moment of obtaining the current value of the parameter p, expressed in seconds.

The object Op in the software system is modeled by the process P1(M1). The
software module M1 implements the computation of the function p=F(t) and places
the obtained current value of the parameter p into the named memory created in
advance during the loading of the RTA. The named memory is created by the
process P2.

The RTA performing the monitoring is implemented in the software system as the
process P2(M2), launched based on the module M2 (P2 is launched first; P2
itself launches P1):

The process P1, starting from t=0, periodically with a given frequency updates
the current value of the parameter p in the named memory.

The process P2, starting from the time moment t=0, periodically with a given
period Δt reads the current value of the parameter p from the named memory and
forms a timestamped value as a pair — <p, t>. The results of the periodic
reading of the parameter p values and the corresponding time label t are used
by the process P2 to record into a text file (the trend file of the parameter
p) a character string in which the character representation of the parameter p
value and the corresponding time moment t are separated by the tabulation
character \t in the format, and the whole string is terminated by the control
character \n: "<p>\t<t>\n>"

The processes P1 and P2 must be synchronized on the time moment t=0 (the
process P2 must receive the first value of the parameter p at the moment t=0).
The process P2 does not start reading values until P1 sends the signal
permitting the read: P1 waits for the SIGUSR1 signal; upon receiving the signal
the process calls the handler which sets the flags permitting the start of
reading values from the named memory (if the messages READY_TO_START_TIMER and
READY_TO_START_READ have been sent) — until the flags are raised, P2 does not
read values from the named memory.

When the moment t=T arrives, the work of the software system must terminate
immediately (all processes terminate).

Present the results of the RTA as a graph of the trend of the parameter p(t),
for example by loading the content of the obtained trend file into MS EXCEL.

![](../about/03-realtime-app-2.png)

The figure shows the graph of the trend of the parameter p. The graph values
were obtained as a result of the execution of the developed application. The
graph was built with the Microsoft Office Excel 2019 program.

On the X axis lie the values of the time T. On the Y axis lie the values of
the function of the elapsed time F(T).

![](../about/03-realtime-app-3.png)

## 4. API problems <a name="lab4"></a>

### 135. Run-time linking

Develop a program that provides loading of a dynamic library at run time. At
launch, the program is passed the name of the dynamic library, the name of the
function that must be called, and its argument. The function in the library
takes an int and returns an int. The returned result must be printed on a
separate line (ending with the new-line character \n) to stdout.

Example invocation
```./solution libShared.so someSecretFunctionPrototype 8 16```

In the example, the library libShared.so must be loaded, the function
someSecretFunctionPrototype called in it, with the argument 8. The result (16)
is printed to stdout.

### 352. Finding the ppid using procfs

Develop a program named solution that finds the parent PID of the current process in
the proc filesystem and prints the found value to the console. The value
returned by the functions ("функций" in the source — sic) must be printed on a
separate line (it must end with the new-line character \n) to stdio.

Example invocation
```
./solution
13221
```

### 353. Finding the ppid using procfs

Develop a program named solution that finds and counts the number of processes named
genenv on the running Linux system.

Example invocation
```
./solution
13
```

### 354. Finding the path to init for a given pid

Develop a program named solution that, for a given pid, finds the path in the process
tree to the process with identifier 1 (init). The identifier of each found
process is printed on a separate line.

Example invocation
```
./solution 1766
1766
1299
465
1
```

### 461. Reading console output
Some utility produces rather large output, and all you need is to count the
number of '0' characters in this output. The utility takes 1 parameter at
launch. You must develop a program that launches the named utility with the
given parameter and counts the number of '0' characters in its output. Your
program takes 2 parameters as input: the name of the utility, in the current
directory, and its parameter. After counting, your program must print the found
number of '0' on a separate line, ending with the end-of-line character.

```
Example invocation
./solution someprog param
234222
```

### 463. Counting signals

Develop an application able to handle the SIGUSR1, SIGUSR2 and SIGTERM signals.
After startup, upon arrival of one of the signals SIGUSR1 or SIGUSR2, your
application must accumulate the running count for each of the signals, and after
the arrival of the SIGTERM signal you must print to standard output 2 numbers
separated by a space, corresponding to the number of SIGUSR1 and SIGUSR2
signals handled, and terminate the program. The output ends with the
end-of-line character.

```
Example invocation
./solution
79 38
```

### 464. The "correct" daemon

Equip the daemon with a SIGURG handler which must make the daemon terminate its
work.

```
Example invocation
./solution
13336
```

### 465. Shared memory

The system contains 2 shared-memory regions filled with some numbers (of type
int). Each of the regions is 1000 bytes long. You must develop an application
that pairwise sums the first 100 numbers of these regions and puts the sums
into a new region of memory (created by your application) 1000 bytes long. Thus,
after your application finishes, there must exist a shared-memory region of
1000 bytes containing 100 sums at its beginning. Before finishing, the
application prints to standard input/output the key of the created region,
terminated by the end-of-line character. Your application takes as input the
keys of the existing memory regions.

```
Example invocation
./solution 456764 456768
512997
```

### 571. Host Resolver

Develop a command-line utility that takes a host name as input and prints to
standard output the list of IP addresses associated with that name.

```
Example invocation
./solution yandex.ru
213.180.204.3
93.158.134.3
213.180.193.3
```

### 572. UDP Log Service

Develop a UDP server for logging (collecting and writing) messages. On startup
the server takes a parameter — the port number on which requests will be
received. Each request arriving at the server is a string not exceeding 5K in
size. The server's task is to print the arriving strings to standard
input/output, terminated by the end-of-line character.

The server terminates when it receives a string containing only the text 'OFF'
and ending with the new-line character '\n'.

The server uses the local address 127.0.0.1

Example invocation
```
./solution 22476
foo
bar
foo bar baz
```

### 573. TCP String Sorter

Develop a TCP server intended for sorting characters in a string. The server
receives strings terminated by the character '\0', sorts their characters in
the order of descending ASCII codes and sends them back to the client as a
string terminated by '\0'. The server stops after receiving a string containing
only 'OFF'.

On startup the server takes the port number as a command-line parameter. The
bind is performed on the address 127.0.0.1

Example invocation
```
./solution 13555
```

---

## Translator's notes (quirks of the 2021 source, preserved not fixed)

1. Section 1 "Assignment" uses the placeholder notation "P?" in two paragraphs
   (seven occurrences) — the original literally reads "Р?(М3)"/"Р?(М2)" (the
   concrete process numbers were left unexpanded). Kept as-is.
2. Section 1 numbering mismatch between its halves: "Assignment" names the
   descendants P4/P5, while "Execution order" names them P21/P31; the sentence
   "Process P1, upon receiving a message from process P1 or P5" reproduces the
   original ("от процесса Р1 или Р5"), most likely a typo for "P2 or P3".
3. The original mixes Cyrillic and Latin look-alike letters for the same
   entities: "Р"/P, "М"/M, "Т"/T (including "t∈[0,Т]", "t=Т") and the axis name
   "Х"/X (e.g. "процессом Р1(М1)" then "process P2"); the translation uses
   Latin everywhere except the explicitly quoted Russian fragments.
4. Typos kept in quotes with "sic": "соей" (§2, for "своей"), "вшенем" (§3, for
   "внешнем"), "функций" (§4/352 grammar), "stdio" (§4/352, likely for stdout).
5. §4/465: the example keys are reproduced from the Russian source verbatim
   (456764, 456768). Code-fence placement was normalized in translation (the
   source sometimes glued the closing fence to the last example line, e.g.
   "512997```"); content of the examples is unchanged.
6. The heading "353. Finding the ppid using procfs" repeats the heading of 352 in
   the original although the task counts processes named genenv; kept.
7. The format string in §3 is quoted verbatim from the source including the
   trailing ">" character ("<p>\t<t>\n>").
8. §1 "После получения сообщении от P21 и P31" — case typo in the source ("сообщении"
   for "сообщений"); normalized silently in the translation.
9. §1 "процесс P21 разблокируются" — number/agreement typo in the source; normalized
   silently.
10. §2 "Вначале … запускает первой" — tautology of the source; rendered as plain
    English rather than mirrored.
11. §3 "в результате выполнения, разработанного приложения" — spurious comma in the
    source; removed silently.
12. §3 "знаком табуляции \t формата" — truncated phrase order in the source ("in the
    format" left dangling); preserved in place, note covers it together with the
    trailing ">" of the format string (note 7).
13. §3 "по моменту времени t=0. (процесс Р2 должен…)" — the source has a period before
    the parenthesis; merged into one sentence in the translation.
14. §4: the caption "Example invocation" sits inside the code block for 461/463/464/
    465/571 and outside it for 135/352/353/354/572/573 — inconsistency of the source,
    mirrored as-is (see note 5 about fence placement).
15. §4/465 and 572: the source says "to standard input/output stream" where output is
    meant; preserved literally (compare note 4 for "stdio" in 352).
