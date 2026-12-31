#include <stdio.h>

/* 352: find the parent pid of the current process via procfs. */
int main(void)
{
    long long int ppid = 0;
    FILE *f = fopen("/proc/self/stat", "r");
    if (f == NULL) {
        perror("open /proc/self/stat");
        return 1;
    }

    if (fscanf(f, "%*d %*s %*c %lld", &ppid) != 1) {
        fprintf(stderr, "failed to parse /proc/self/stat\n");
        fclose(f);
        return 1;
    }

    printf("%lld\n", ppid);

    fclose(f);
    return 0;
}
