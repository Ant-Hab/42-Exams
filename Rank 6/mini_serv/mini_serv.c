#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <stdio.h>

int sockfd, max_fd, next_id = 0;
int client_ids[65536];
char *msgs[65536];
fd_set active, readyRead, readyWrite;
char bufRead[65536], bufWrite[65536];

void fatal() {
    write(2, "Fatal error\n", 12);
    exit(1);
}

// Sends a message to all active clients except the author (and the server itself)
void notify(int author, char *str) {
    for (int fd = 0; fd <= max_fd; fd++) {
        if (FD_ISSET(fd, &readyWrite) && fd != author && fd != sockfd)
            send(fd, str, strlen(str), 0);
    }
}

// =========================================================================
// NOTE: DO NOT MEMORIZE THESE TWO FUNCTIONS! 
// They are provided in the subject's main.c during the exam. Copy-paste them.
// =========================================================================
int extract_message(char **buf, char **msg) {
    char *newbuf;
    int i = 0;
    *msg = 0;
    if (*buf == 0) return (0);
    while ((*buf)[i]) {
        if ((*buf)[i] == '\n') {
            newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
            if (newbuf == 0) return (-1);
            strcpy(newbuf, *buf + i + 1);
            *msg = *buf;
            (*msg)[i + 1] = 0;
            *buf = newbuf;
            return (1);
        }
        i++;
    }
    return (0);
}

char *str_join(char *buf, char *add) {
    char *newbuf;
    int len = (buf == 0) ? 0 : strlen(buf);
    newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
    if (newbuf == 0) return (0);
    newbuf[0] = 0;
    if (buf != 0) strcat(newbuf, buf);
    free(buf);
    strcat(newbuf, add);
    return (newbuf);
}
// =========================================================================

int main(int ac, char **av) {
    if (ac != 2) {
        write(2, "Wrong number of arguments\n", 26);
        exit(1);
    }

    // 1. Setup the Server Socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) fatal();

    struct sockaddr_in servaddr;
    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(2130706433); // IP: 127.0.0.1
    servaddr.sin_port = htons(atoi(av[1]));

    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) fatal();
    if (listen(sockfd, 10) < 0) fatal();

    // 2. Initialize fd_set
    FD_ZERO(&active);
    FD_SET(sockfd, &active);
    max_fd = sockfd;

    // 3. Core Loop
    while (1) {
        readyRead = readyWrite = active;
        if (select(max_fd + 1, &readyRead, &readyWrite, NULL, NULL) < 0) continue;

        for (int fd = 0; fd <= max_fd; fd++) {
            if (FD_ISSET(fd, &readyRead)) {
                
                // Case A: New client connection
                if (fd == sockfd) {
                    int connfd = accept(sockfd, NULL, NULL);
                    if (connfd < 0) continue;
                    
                    FD_SET(connfd, &active);
                    max_fd = (connfd > max_fd) ? connfd : max_fd;
                    client_ids[connfd] = next_id++;
                    msgs[connfd] = NULL;
                    
                    sprintf(bufWrite, "server: client %d just arrived\n", client_ids[connfd]);
                    notify(connfd, bufWrite);
                } 
                // Case B: Existing client sends data or disconnects
                else {
                    int read_bytes = recv(fd, bufRead, 65535, 0);
                    
                    // Client Disconnects
                    if (read_bytes <= 0) {
                        sprintf(bufWrite, "server: client %d just left\n", client_ids[fd]);
                        notify(fd, bufWrite);
                        
                        free(msgs[fd]);
                        msgs[fd] = NULL;
                        FD_CLR(fd, &active);
                        close(fd);
                    } 
                    // Client Sends Message
                    else {
                        bufRead[read_bytes] = '\0';
                        msgs[fd] = str_join(msgs[fd], bufRead);
                        if (msgs[fd] == NULL) fatal();
                        
                        char *msg;
                        int ret;
                        while ((ret = extract_message(&msgs[fd], &msg)) == 1) {
                            sprintf(bufWrite, "client %d: ", client_ids[fd]);
                            notify(fd, bufWrite);
                            notify(fd, msg);
                            free(msg);
                        }
                        if (ret == -1) fatal();
                    }
                }
            }
        }
    }
    return 0;
}