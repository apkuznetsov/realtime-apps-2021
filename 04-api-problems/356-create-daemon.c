#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int daemonize()
{
    int pid;

    if (getppid() == 1) return 0;

    pid = fork();

    if (pid < 0) exit(1);
    else if (pid != 0) exit(0);

    {   /* the pid must reach the caller before stdout is closed: stdout is
           fully buffered when redirected, close() would silently drop it */
        char buf[32];
        int n = snprintf(buf, sizeof buf, "%d\n", (int) getpid());
        ssize_t written = write(STDOUT_FILENO, buf, (size_t) n);
        (void) written;
    }

    setsid();
    chdir("/");

    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);

    return 0;
}

int main(void)
{
    daemonize();
    while (1) sleep(600);
    return 0;
}
