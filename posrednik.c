#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/msg.h>
#include <unistd.h>

struct sporocilo {
    long mtype;
    char mtext[1024];
};

int main(void) {
    key_t key, keyMsg;
    int shmid, semid, msqid;
    char *addr;
    struct sembuf operacije[1];
    struct sporocilo msg;

    char trenutno[1024];
    char prejsnje[1024] = "";
    int stPrejetih = 0;

    if((key = ftok("/tmp", 'A')) == -1) {
        perror("ftok A");
        exit(1);
    }

    if((keyMsg = ftok("/tmp", 'B')) == -1) {
        perror("ftok B");
        exit(1);
    }

    if((msqid = msgget(keyMsg, 0666 | IPC_CREAT)) < 0) {
        perror("msgget");
        exit(1);
    }

    if((shmid = shmget(key, 1024, 0666)) < 0) {
        perror("shmget");
        exit(1);
    }

    if((semid = semget(key, 1, 0666)) < 0) {
        perror("semget");
        exit(1);
    }

    addr = (char *) shmat(shmid, NULL, 0);
    if(addr == (char *) -1) {
        perror("shmat");
        exit(1);
    }

    msg.mtype = 1;

    while(1) {
        sleep(1);

        operacije[0].sem_num = 0;
        operacije[0].sem_op = -1;
        operacije[0].sem_flg = 0;
        if(semop(semid, operacije, 1) < 0) {
            perror("semop lock");
            exit(1);
        }

        strncpy(trenutno, addr, sizeof(trenutno) - 1);
        trenutno[sizeof(trenutno)-1] = '\0';

        operacije[0].sem_op = 1;
        if(semop(semid, operacije, 1) < 0) {
            perror("semop unlock");
            exit(1);
        }

        if(trenutno[0] == '\0') {
            if(stPrejetih == 0) {
                continue;
            }

            msg.mtext[0] = '\0';
            if(msgsnd(msqid, &msg, 1, 0) < 0)
                perror("msgsnd");
            printf("Posrednik: poslal prazno sporocilo, konec.\n");
            break;
        }

        if(stPrejetih == 0 || strcmp(trenutno, prejsnje) != 0) {
            strcpy(msg.mtext, trenutno);
            if(msgsnd(msqid, &msg, strlen(msg.mtext) + 1, 0) < 0) {
                perror("msgsnd");
                exit(1);
            }
            printf("Posrednik: poslal '%s'\n", trenutno);
            strcpy(prejsnje, trenutno);
            stPrejetih++;
        }
    }

    shmdt(addr);
    if(shmctl(shmid, IPC_RMID, NULL) < 0)
        perror("shmctl IPC_RMID");
    if(semctl(semid, 0, IPC_RMID) < 0)
        perror("semctl IPC_RMID");

    return 0;
}