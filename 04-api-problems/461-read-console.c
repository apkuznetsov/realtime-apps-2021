#include <stdio.h>
#include <string.h>

// Чтение консольного вывода: посчитать символы '0' в выводе утилиты,
// запускаемой с одним параметром (имя утилиты и её параметр — argv[1..2]).

int main(int argc, char *argv[])
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s <utility> <param>\n", argv[0]);
        return 1;
    }

    FILE *f;
    int count = 0;
    char buf[0x100];
    int buf_size = sizeof(buf);

    char cmd[512];
    snprintf(cmd, sizeof cmd, "%.240s %.200s", argv[1], argv[2]);

    if ((f = popen(cmd, "r")) != NULL) {
        while (fgets(buf, buf_size, f) != NULL) {
            for (int i = 0; i < buf_size; i++) {
                if (buf[i] == '\0') {
                    break;
                } else if (buf[i] == '0') {
                    count++;
                }
            }
        }
        pclose(f);
    } else {
        perror("popen");
        return 1;
    }

    printf("%d\n", count);

    return 0;
}
