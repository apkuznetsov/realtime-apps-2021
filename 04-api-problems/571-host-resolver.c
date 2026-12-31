#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

/* 571: print the IPv4 addresses associated with a host name. */
int main(int argc, char const *argv[])
{
    if (argc != 2) {
        printf("Enter hostname\n");
        return -1;
    }

    struct addrinfo hints;
    struct addrinfo *res = NULL;

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;      /* the task prints IPv4 addresses only */
    hints.ai_socktype = SOCK_STREAM;

    int err = getaddrinfo(argv[1], NULL, &hints, &res);
    if (err != 0) {
        printf("Error\n");
        return -1;
    }

    char ip[INET_ADDRSTRLEN];
    for (struct addrinfo *p = res; p != NULL; p = p->ai_next) {
        struct sockaddr_in *a = (struct sockaddr_in *) p->ai_addr;
        if (inet_ntop(AF_INET, &a->sin_addr, ip, sizeof ip) != NULL)
            printf("%s\n", ip);
    }

    freeaddrinfo(res);
    return 0;
}
