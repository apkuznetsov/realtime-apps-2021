#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* 572: UDP log service — echo received lines until a bare "OFF\n". */
struct sockaddr_in local;

int main(int argc, char const *argv[])
{
    if (argc != 2) {
        printf("Enter port number\n");
        return -1;
    }

    int s_id = socket(AF_INET, SOCK_DGRAM, 0);
    if (s_id == -1) {
        printf("Socket was not created\n");
        return -1;
    }

    int opt = 1;
    setsockopt(s_id, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);

    memset(&local, 0, sizeof local);
    inet_pton(AF_INET, "127.0.0.1", &local.sin_addr);
    local.sin_port = htons((unsigned short) atoi(argv[1]));
    local.sin_family = AF_INET;

    if (bind(s_id, (struct sockaddr *) &local, sizeof local) == -1) {
        perror("bind");
        close(s_id);
        return -1;
    }

    const int BUFFER_SIZE = 5000;
    char buf[BUFFER_SIZE];

    while (1) {
        ssize_t len = read(s_id, buf, (size_t) BUFFER_SIZE - 1);
        if (len <= 0)
            continue; /* transient read error/empty datagram, keep serving */
        buf[len] = '\0';
        if (strcmp(buf, "OFF\n") == 0)
            break;
        else
            printf("%s\n", buf);
    }

    close(s_id);
    return 0;
}
