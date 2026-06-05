#ifndef _POSIX_C_SOURCE
#    define _POSIX_C_SOURCE 200112L
#endif /* _POSIX_C_SOURCE */
#include "echo_server.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "../http/http.h"
#include "../logger/logger.h"

#define BUFFER_SIZE 1024

extern volatile sig_atomic_t server_running;

void respond(int client_fd, const char *buffer, ssize_t bytes, struct log *l)
{
    ssize_t total = 0;
    ssize_t sent = 0;
    while (total != bytes)
    {
        sent = send(client_fd, buffer + total, bytes - total, 0);
        if (sent == -1)
        {
            logger(l->log_file, l->out, REGULAR, "Send failed\n");
            return;
        }
        total += sent;
    }
    if (get_method() == 0)
    {
        struct stat st;
        if (stat(get_file_path(), &st) == -1)
            return;

        int file_fd = open(get_file_path(), O_RDONLY);
        if (file_fd == -1)
        {
            return;
        }

        off_t offset = 0;
        size_t reste = st.st_size;
        ssize_t sent2 = 0;

        while (reste > 0)
        {
            sent2 = sendfile(client_fd, file_fd, &offset, reste);

            if (sent2 == -1)
            {
                logger(l->log_file, l->out, REGULAR, "sendfile failed\n");
            }
            if (sent2 == 0)
            {
                break;
            }

            reste -= sent2;
        }
        close(file_fd);
    }
}

int create_and_bind(const char *node, const char *service, struct log *l)
{
    struct addrinfo hints = { 0 };
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    struct addrinfo *res = NULL;

    if (getaddrinfo(node, service, &hints, &res) == -1)
    {
        logger(l->log_file, l->out, REGULAR,
               "create_and_bind: failed getaddrinfo");
        return -1;
    }

    int sockfd = -1;

    for (struct addrinfo *p = res; p != NULL; p = p->ai_next)
    {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1)
            continue;

        int yes = 1;
        setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
        if (bind(sockfd, p->ai_addr, p->ai_addrlen) != -1)
            break;

        close(sockfd);
        sockfd = -1;
    }

    freeaddrinfo(res);
    return sockfd;
}

void communicate(int client_fd, struct log *l, struct config *config,
                 char *client_ip)
{
    ssize_t bytes = 0;
    char buffer[BUFFER_SIZE];
    bytes = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
    if (bytes > 0)
    {
        buffer[bytes] = '\0';
        char *response = parse_request(buffer, config, client_ip);
        logger(l->log_file, l->out, REGULAR, "Sending response");
        respond(client_fd, response, strlen(response), l);
        free(response);
    }
}

void start_server(int server_socket, struct log *l, struct config *config)
{
    if (listen(server_socket, SOMAXCONN) == -1)
        return;

    struct sockaddr_in addr;
    socklen_t addr_len = sizeof(addr);

    while (server_running)
    {
        int cfd = accept(server_socket, (struct sockaddr *)&addr, &addr_len);

        if (cfd == -1)
        {
            if (errno == EINTR)
            {
                if (!server_running)
                    break;
            }
            continue;
        }
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        logger(l->log_file, l->out, REGULAR, "");
        logger(l->log_file, l->out, REGULAR, "Client connected");
        communicate(cfd, l, config, client_ip);
        close(cfd);
        logger(l->log_file, l->out, REGULAR, "Client disconnected");
    }
}

/*int main(int argc, char *argv[])
{
  if (argc!=3)
    errx(1, "Usage %s <ip> <port>", argv[0]);

  int socket_fd = create_and_bind(argv[1],argv[2]);
  if (socket_fd == -1)
    errx(1, "something happend");

  start_server(socket_fd);
  close(socket_fd);

  return 0;
}*/
