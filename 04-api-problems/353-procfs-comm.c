#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 353: count processes named "genenv" via /proc/<pid>/comm. */
#define NAME_BUF 16 /* fits "genenv" + '\n' + '\0' */

int main(void)
{
    DIR *d = opendir("/proc");
    if (d == NULL) {
        perror("opendir /proc");
        return 1;
    }

    struct dirent *entry;
    char path[512];
    char pname[NAME_BUF];

    int count = 0;

    while ((entry = readdir(d)) != NULL) {
        if (!isdigit((unsigned char)entry->d_name[0]))
            continue;

        snprintf(path, sizeof path, "/proc/%.240s/comm", entry->d_name);
        FILE *f = fopen(path, "r");
        if (f == NULL)
            continue; /* the process vanished between readdir and fopen */

        if (fgets(pname, sizeof pname, f) != NULL &&
            strcmp(pname, "genenv\n") == 0)
            count++;

        fclose(f);
    }

    closedir(d);

    printf("%d\n", count);

    return 0;
}
