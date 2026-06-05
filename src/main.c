#include <err.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "config/config.h"
#include "daemon/daemon.h"
#include "http/http.h"
#include "logger/logger.h"
#include "server/echo_server.h"
#include "utils/string/string.h"

int main(int argc, char *argv[])
{
    struct config *config = parse_configuration(argc, argv);
    if (!config)
    {
        fprintf(stderr, "Invalid config\n");
        return 2;
    }
    setup_signal_handler();

    int out = 0;
    if (config->daemon == NO_OPTION && !config->log_file)
        out = 1;
    if (config->log == false)
        out = 2;

    struct log *l = malloc(sizeof(struct log));
    if (!l)
        return 2;

    l->log_file = config->log_file;
    l->out = out;
    int res = 0;

    switch (config->daemon)
    {
    case START:
        logger(config->log_file, out, REGULAR, "Start daemon");
        res = daemon_start(config->pid_file);
        if (res == 1)
        {
            logger(config->log_file, out, REGULAR, "Daemon running. PID: %d",
                   getpid());
            int socket_fd =
                create_and_bind(config->servers->ip, config->servers->port, l);
            if (socket_fd == -1)
                _exit(1);
            change_global_server_socket(socket_fd);

            logger(config->log_file, out, REGULAR, "Daemon socket created\n");
            logger(config->log_file, out, REGULAR,
                   "---------------------------");
            logger(config->log_file, out, REGULAR, "Server: %.*s",
                   config->servers->server_name->size,
                   config->servers->server_name->data);
            logger(config->log_file, out, REGULAR, "IP: %s PORT: %s",
                   config->servers->ip, config->servers->port);
            logger(config->log_file, out, REGULAR,
                   "---------------------------");
            start_server(socket_fd, l, config);
            close(socket_fd);
            logger(config->log_file, out, REGULAR, "Daemon stopped");
            _exit(0);
        }
        if (res == 0)
            return 0;
        break;
    case STOP:
        logger(config->log_file, out, REGULAR, "Stopping Daemon\n");
        res = daemon_stop(config->pid_file);
        break;
    case RESTART:
        logger(config->log_file, out, REGULAR, "Restarting daemon");
        res = daemon_restart(config->pid_file);
        if (res == 1)
        {
            logger(config->log_file, out, REGULAR, "Daemon running. PID: %d",
                   getpid());
            int socket_fd =
                create_and_bind(config->servers->ip, config->servers->port, l);
            if (socket_fd == -1)
                _exit(1);
            change_global_server_socket(socket_fd);
            logger(config->log_file, out, REGULAR, "Daemon socket created");
            start_server(socket_fd, l, config);
            close(socket_fd);
            logger(config->log_file, out, REGULAR, "Daemon stopped");
            _exit(0);
        }
        break;
    case NO_OPTION:
        logger(config->log_file, out, REGULAR, "Daemon running NO_OPTION");
        int socket_fd =
            create_and_bind(config->servers->ip, config->servers->port, l);
        if (socket_fd == -1)
            errx(1, "Something happend");
        change_global_server_socket(socket_fd);
        start_server(socket_fd, l, config);
        close(socket_fd);
        break;
    default:
        fprintf(stderr, "Unknown daemon option\n");
        res = 2;
        break;
    }

    config_destroy(config);
    clean_everything();
    free(l);
    return res;
}

// DEBUG

/*printf("------CONFIG------\n");
    printf("pid_file = %s\n", config->pid_file);
    printf("log_file = %s\n", config->log_file);
    printf("log = %d\n", config->log);
    printf("daemon = %d\n", config->daemon);

    printf("-----SERVERS-----\n");
    printf("server_name = ");
    struct string *string = config->servers->server_name;
    for (size_t i = 0; i < string->size; i++)
    {
        printf("%c", string->data[i]);
    }
    printf("\n");
    printf("port = %s\n", config->servers->port);
    printf("ip = %s\n", config->servers->ip);
    printf("root_dir = %s\n", config->servers->root_dir);
    printf("default_file = %s\n", config->servers->default_file);*/
