#include <stdio.h>
#include <stdlib.h>

/* 354: print the chain of pids from the given pid up to init (pid 1). */
static int pid_searching(long int pid_number, long int *ppid_out)
{
    char path[512];
    long int ppid = 0;

    snprintf(path, sizeof path, "/proc/%ld/stat", pid_number);

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        perror(path);
        return -1;
    }

    if (fscanf(f, "%*d %*s %*c %ld", &ppid) != 1) {
        fprintf(stderr, "failed to parse %s\n", path);
        fclose(f);
        return -1;
    }

    fclose(f);
    *ppid_out = ppid;
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc <= 1) {
        printf("Enter arguments!\n");
        return 1;
    }

    long int result_pid = atol(argv[1]);

    while (result_pid != 1) {
        printf("%ld\n", result_pid);
        long int ppid;
        if (pid_searching(result_pid, &ppid) != 0 || ppid == result_pid) {
            fprintf(stderr, "broken process chain at pid %ld\n", result_pid);
            return 1;
        }
        result_pid = ppid;
    }

    printf("%ld\n", result_pid);
    return 0;
}
