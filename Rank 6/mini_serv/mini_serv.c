#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>

int sockfd, max_fd, next_id, ids[65536];
char *msgs[65536], *out[65536], b[65536];
fd_set active, rd, wr;

void fatal(void)
{
    write(2, "Fatal error\n", 12);
    exit(1);
}

/* ---- extract_message and str_join from the exam go here ---- */

void notify(int from, char *s)
{
    for (int fd = 0; fd <= max_fd; fd++)
        if (fd != sockfd && fd != from && FD_ISSET(fd, &active))
            if (!(out[fd] = str_join(out[fd], s)))
                fatal();
}

int main(int ac, char **av)
{
    if (ac != 2)
    {
        write(2, "Wrong number of arguments\n", 26);
        exit(1);
    }
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(2130706433);
    a.sin_port = htons(atoi(av[1]));
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0 || bind(sockfd, (void *)&a, sizeof(a)) < 0 || listen(sockfd, 10) < 0)
        fatal();
    FD_SET(sockfd, &active);
    max_fd = sockfd;

    for (;;)
    {
        rd = active;
        FD_ZERO(&wr);
        for (int fd = 0; fd <= max_fd; fd++)
            if (out[fd])
                FD_SET(fd, &wr);
        if (select(max_fd + 1, &rd, &wr, 0, 0) < 0)
            fatal();

        for (int fd = 0; fd <= max_fd; fd++)
        {
            if (FD_ISSET(fd, &wr) && out[fd])
            {
                int n = send(fd, out[fd], strlen(out[fd]), 0);
                if (n > 0)
                {
                    char *o = out[fd];
                    int i = 0;
                    while (o[n + i])
                        o[i] = o[n + i], i++;
                    o[i] = 0;
                    if (!*o)
                        free(o), out[fd] = 0;
                }
            }
            if (!FD_ISSET(fd, &rd))
                continue;
            if (fd == sockfd)
            {
                int c = accept(sockfd, 0, 0);
                if (c < 0)
                    fatal();
                FD_SET(c, &active);
                if (c > max_fd)
                    max_fd = c;
                ids[c] = next_id++;
                sprintf(b, "server: client %d just arrived\n", ids[c]);
                notify(c, b);
            }
            else
            {
                int n = recv(fd, b, 65535, 0);
                if (n <= 0)
                {
                    sprintf(b, "server: client %d just left\n", ids[fd]);
                    notify(fd, b);
                    free(msgs[fd]);
                    free(out[fd]);
                    msgs[fd] = out[fd] = 0;
                    FD_CLR(fd, &active);
                    close(fd);
                    continue;
                }
                b[n] = 0;
                if (!(msgs[fd] = str_join(msgs[fd], b)))
                    fatal();
                char *m;
                int r;
                while ((r = extract_message(&msgs[fd], &m)) == 1)
                {
                    sprintf(b, "client %d: ", ids[fd]);
                    notify(fd, b);
                    notify(fd, m);
                    free(m);
                }
                if (r < 0)
                    fatal();
            }
        }
    }
}