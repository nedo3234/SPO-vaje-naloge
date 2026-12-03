#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <unistd.h>


union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};


int main(void) {
    key_t key;
    int shmid, semid;
    char *addr;
    struct sembuf operacije[1];
    union semun argument;

    if((key = ftok("/tmp", 'A')) == -1) {
        perror("ftok");
        exit(1);
    }

    if((shmid = (shmget(key, 1024, 0666 | IPC_CREAT))) == -1) {
        perror("shmget");
        exit(1);
    }

    if((semid = semget(key, 1, 0666 | IPC_CREAT)) == -1) {
        perror("semget");
        exit(1);
    }

    addr = (char *) shmat(shmid, NULL, 0);
    if(addr == (char *) -1) {
        perror("shmat");
        exit(1);
    }

    argument.val = 1;
    if(semctl(semid, 0, SETVAL, argument) < 0) {
        perror("semctl");
        exit(1);
    }
    int stSporocil = 0;

    while(stSporocil < 5) {
        sleep(2);
        operacije[0].sem_num = 0;
        operacije[0].sem_op = -1;
        operacije[0].sem_flg = 0;
        if(semop(semid, operacije, 1) == -1) {
            perror("semop lock");
            exit(1);
        }

        stSporocil++;
        if(stSporocil < 5) {
            snprintf(addr, 1024, "ID %d: To je sporocilo.", stSporocil);
        } else {
            addr[0] = '\0';
        }
        printf("Generator: zapisal sporocilo %d\n", stSporocil);

        sleep(2);

        operacije[0].sem_op = 1;
        if(semop(semid, operacije, 1) < 0) {
            perror("semop unlock");
            exit(1);
        }
    }

    shmdt(addr);
    return 0;
}
