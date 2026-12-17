#include <sys/socket.h> // socket
#include <netinet/in.h>
#include <unistd.h> // read
#include <arpa/inet.h> // pton
#include <string.h>
#include <strings.h> // bzero
#include <stdio.h>
#include <stdlib.h>

#define MAXLINE 4096
#define SA struct sockaddr
#define err_sys(mess) { printf("Error: %s\n", mess); exit(1); }

int main(int argc, char *argv[]) {
    int sockfd, n;
    int port = (argc > 1) ? atoi(argv[1]) : 9876;
    struct sockaddr_in servaddr;
    char vnos[MAXLINE], odg[MAXLINE + 1];

    if((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
        err_sys("socket")

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);

    if(inet_pton(AF_INET, "127.0.0.1", &servaddr.sin_addr) <= 0)
        err_sys("inet_pton error")
    
    if(connect(sockfd, (SA *)&servaddr, sizeof(servaddr)) < 0)
        err_sys("connect error")

    while(fgets(vnos, sizeof(vnos), stdin) != NULL) {
        if(write(sockfd, vnos, strlen(vnos)) < 0)
            err_sys("write error")
        
        if((n = read(sockfd, odg, MAXLINE)) < 0)
            err_sys("read error")
        if(n == 0) {
            printf("Streznik je zaprl povezavo.\n");
            break;
        }
        odg[n] = 0;
        fputs(odg, stdout);
    }

    close(sockfd);
    exit(0);
}