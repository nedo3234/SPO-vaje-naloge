#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>

struct sporocilo {
    long mtype;
    char mtext[1024];
};

int main(int argc, char *argv[]) {
    key_t keyMsg;
    int msqid;
    FILE *f;
    struct sporocilo msg;

    if(argc != 2) {
        fprintf(stderr, "Uporaba: %s <ime_datoteke>\n", argv[0]);
        exit(1);
    }

    f = fopen(argv[1], "w");
    if(f == NULL) {
        perror("fopen");
        exit(1);
    }

    if((keyMsg = ftok("/tmp", 'B')) == -1) {
        perror("ftok");
        exit(1);
    }

    if((msqid = msgget(keyMsg, 0666)) < 0) {
        perror("msgget");
        exit(1);
    }

    while(1) {
        ssize_t n = msgrcv(msqid, &msg, sizeof(msg.mtext), 1, 0);
        if(n < 0) {
            perror("msgrcv");
            exit(1);
        }

        if(msg.mtext[0] == '\0') {
            printf("Zapisovalec: prejel prazno sporocilo, konec.\n");
            break;
        }

        fprintf(f, "%s\n", msg.mtext);
        fflush(f);
        printf("Zapisovalec: zapisal '%s'\n", msg.mtext);
    }

    fclose(f);

    if(msgctl(msqid, IPC_RMID, NULL) < 0)
        perror("msgctl IPC_RMID");
    
    return 0;
}