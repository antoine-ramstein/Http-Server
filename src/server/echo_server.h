#ifndef SERVER_H
#define SERVER_H

#include <unistd.h>

#include "../config/config.h"

struct log
{
    char *log_file;
    int out;
};

int create_and_bind(const char *node, const char *service, struct log *l);
void communicate(int client_fd, struct log *l, struct config *config,
                 char *client_ip);
void start_server(int server_socket, struct log *l, struct config *config);
void respond(int client_fd, const char *buffer, ssize_t bytes, struct log *l);

#endif /* !SERVER_H */
