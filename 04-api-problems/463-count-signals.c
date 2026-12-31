#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* 463: count SIGUSR1/SIGUSR2 deliveries, print both counters on SIGTERM. */
static volatile sig_atomic_t counter1 = 0;
static volatile sig_atomic_t counter2 = 0;

static void increment_counter1(int signo)
{
    (void)signo;
    counter1 += 1;
}

static void increment_counter2(int signo)
{
    (void)signo;
    counter2 += 1;
}

static void exit_program(int signo)
{
    (void)signo;
    /* async-signal-safe output: write(2) + _exit(2), no stdio */
    char buf[64];
    int n = snprintf(buf, sizeof buf, "%d %d\n",
                     (int)counter1, (int)counter2);
    ssize_t written = write(STDOUT_FILENO, buf, (size_t) n);
    (void) written;
    _exit(0);
}

int main(void)
{
    struct sigaction sa;

    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sa.sa_handler = increment_counter1;
    sigaction(SIGUSR1, &sa, NULL);

    sa.sa_handler = increment_counter2;
    sigaction(SIGUSR2, &sa, NULL);

    sa.sa_handler = exit_program;
    sigaction(SIGTERM, &sa, NULL);

    while (1) {
        pause(); /* woken by handled signals; no busy spin */
    }
}
