#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>

/* 465: sum the first 100 ints of two existing segments into a new one. */
#define SEGSIZE 1000
#define COUNT 100

static int *attach_segment(key_t key, int size)
{
    int shmid = shmget(key, size, 0600);
    if (shmid == -1) {
        perror("shmget");
        exit(1);
    }

    void *addr = shmat(shmid, 0, 0);
    if (addr == (void *) -1) {
        perror("shmat");
        exit(1);
    }

    return (int *) addr;
}

int main(int argc, char *argv[])
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s <key1> <key2>\n", argv[0]);
        return 1;
    }

    key_t key = ftok(argv[0], 1);
    if (key == (key_t) -1) {
        perror("ftok");
        return 1;
    }
    key_t key_1 = atoi(argv[1]);
    key_t key_2 = atoi(argv[2]);

    int *result;
    int *arr_shmaddr1 = attach_segment(key_1, SEGSIZE);
    int *arr_shmaddr2 = attach_segment(key_2, SEGSIZE);

    int shmid = shmget(key, SEGSIZE, IPC_CREAT | 0666);
    if (shmid == -1) {
        perror("shmget result");
        return 1;
    }
    result = shmat(shmid, 0, 0);
    if (result == (void *) -1) {
        perror("shmat result");
        return 1;
    }

    for (int i = 0; i < COUNT; i++) {
        result[i] = arr_shmaddr1[i] + arr_shmaddr2[i];
    }

    shmdt(result);
    shmdt(arr_shmaddr1);
    shmdt(arr_shmaddr2);

    printf("%d\n", key);
    return 0;
}
