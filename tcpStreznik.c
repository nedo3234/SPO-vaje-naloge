#include <sys/socket.h> // socket
#include <netinet/in.h>
#include <unistd.h> // read
#include <arpa/inet.h> // pton
#include <string.h>
#include <strings.h> // bzero
#include <stdio.h>
#include <stdlib.h>

#define MAXLINE 4096
#define LISTENQ 1024
#define SA struct sockaddr
#define err_sys(mess) { fprintf(stderr, "Error: %s\n", mess); exit(1); }


int main(int argc, char *argv[]) {
    int listenfd, connfd, n;
    int port = (argc > 1) ? atoi(argv[1]) : 9876;
    struct sockaddr_in servaddr, cliaddr;
    socklen_t len;
    char buf[MAXLINE + 1], odg[MAXLINE], ip[INET_ADDRSTRLEN];

    if((listenfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    err_sys("socket")

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &servaddr.sin_addr);

    if(bind(listenfd, (SA *)&servaddr, sizeof(servaddr)) < 0)
        err_sys("bind error")
    if(listen(listenfd, LISTENQ) < 0) 
        err_sys("listen error")

    for(;;) {
        len = sizeof(cliaddr);
        if((connfd = accept(listenfd, (SA *)&cliaddr, &len)) < 0)
            err_sys("accept error")

        printf("connection from %s, port %d\n",
            inet_ntop(AF_INET, &cliaddr.sin_addr, ip, sizeof(ip)),
            ntohs(cliaddr.sin_port));

        while((n = read(connfd, buf, MAXLINE)) > 0) {
            buf[n] = 0;
            double num1, num2, rez = 0;
            char op;
            int ok = 0;

            if(sscanf(buf, "%lf %c %lf", &num1, &op, &num2) == 3) {
                ok = 1;
                switch (op)
                {
                case '+':
                    rez = num1 + num2;
                    break;
                
                case '-':
                    rez = num1 - num2;
                    break;

                case '*':
                    rez = num1 * num2;
                    break;

                case '/':
                    if(num2 == 0) 
                        ok = 0;
                    else
                        rez = num1 / num2;
                    break;
                
                default:
                    ok = 0;
                }
            }

            if(ok) snprintf(odg, sizeof(odg), "%g\n", rez);
            else snprintf(odg, sizeof(odg), "NAPAKA\n");

            if(write(connfd, odg, strlen(odg)) < 0)
                err_sys("write error")

        }
        if(n < 0)
            err_sys("read error")

        close(connfd);
    }

}