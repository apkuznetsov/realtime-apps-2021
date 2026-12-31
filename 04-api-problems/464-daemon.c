#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

/* 464: "correct" daemon — finished by SIGURG. */
static void exit_program(int signo)
{
    (void)signo;
    _exit(0);
}

int main(void)
{
    pid_t pid;

    switch (pid = fork()) {
        case -1:
            perror("fork");
            exit(1);
        case 0: {
            setsid();
            chdir("/");
            umask(0);

            /* the pid must reach the caller before stdout is closed */
            char buf[32];
            int n = snprintf(buf, sizeof buf, "%d\n", (int) getpid());
            ssize_t written = write(STDOUT_FILENO, buf, (size_t) n);
            (void) written;

            close(STDIN_FILENO);
            close(STDOUT_FILENO);
            close(STDERR_FILENO);

            struct sigaction sa;
            sigemptyset(&sa.sa_mask);
            sa.sa_flags = 0;
            sa.sa_handler = exit_program;
            sigaction(SIGURG, &sa, NULL);

            while (1) {
                pause(); /* idle daemon: no CPU spin */
            }
        }
        default:
            (void)pid; /* parent: the daemon child is running */
            exit(0);
    }
}
