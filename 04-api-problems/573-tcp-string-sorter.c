#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* 573: TCP string sorter — sort characters by descending ASCII code,
   answer with the NUL-terminated line, stop on a line starting with "OFF". */
struct sockaddr_in server_addr;

int compare_char(const void *a, const void *b)
{
    return (int) *(const unsigned char *) b - (int) *(const unsigned char *) a;
}

int main(int argc, const char *argv[])
{
    if (argc != 2) {
        printf("Enter port number\n");
        return -1;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        printf("Socket is not created\n");
        return -1;
    }

    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);

    memset(&server_addr, 0, sizeof server_addr);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);
    server_addr.sin_port = htons((unsigned short) atoi(argv[1]));
    server_addr.sin_family = AF_INET;

    if (bind(sock, (struct sockaddr *) &server_addr, sizeof server_addr) == -1) {
        printf("Socket was not bound\n");
        close(sock);
        return -1;
    }

    if (listen(sock, 5) == -1) {
        printf("Socket was not listened\n");
        close(sock);
        return -1;
    }

    int cs = accept(sock, NULL, NULL);
    if (cs == -1) {
        printf("Socket was not accepted\n");
        close(sock);
        return -1;
    }

    while (1) {
        char buf[BUFSIZ] = {0};
        char sorted_buf[BUFSIZ] = {0};
        ssize_t read_bytes = read(cs, buf, sizeof buf - 1);
        if (read_bytes <= 0)
            break; /* client gone or read error */
        buf[read_bytes] = '\0';

        if (strncmp(buf, "OFF", 3) == 0)
            break;

        size_t len = strlen(buf);
        memcpy(sorted_buf, buf, (size_t) read_bytes);
        qsort(sorted_buf, len, sizeof *buf, compare_char);
        ssize_t sent = write(cs, sorted_buf, len + 1); /* line + NUL */
        (void) sent;
    }

    close(cs);
    close(sock);
    return 0;
}
