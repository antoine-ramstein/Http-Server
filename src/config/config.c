#include "config.h"

#include <getopt.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../utils/string/string.h"

void config_destroy(struct config *config)
{
    if (!config)
        return;

    if (config->servers)
    {
        if (config->servers->port)
            free(config->servers->port);
        if (config->servers->ip)
            free(config->servers->ip);
        if (config->servers->root_dir)
            free(config->servers->root_dir);
        if (config->servers->default_file)
            free(config->servers->default_file);
        if (config->servers->server_name)
        {
            if (config->servers->server_name->data)
                string_destroy(config->servers->server_name);
            else
            {
                free(config->servers->server_name);
            }
        }
        free(config->servers);
    }
    if (config->pid_file)
        free(config->pid_file);

    if (config->log_file)
        free(config->log_file);
    free(config);
}

struct config *parse_configuration(int argc, char **argv)
{
    struct config *res = malloc(sizeof(struct config));
    if (!res)
        return NULL;

    res->servers = malloc(sizeof(struct server_config));
    if (!res->servers)
    {
        free(res);
        return NULL;
    }
    res->log_file = NULL;
    res->log = true;
    res->servers->default_file = malloc(sizeof(char) * 11);
    strcpy(res->servers->default_file, "index.html");
    res->daemon = NO_OPTION;
    res->pid_file = NULL;
    res->servers->server_name = NULL;
    res->servers->port = NULL;
    res->servers->ip = NULL;
    res->servers->root_dir = NULL;

    struct option options[] = { { "pid_file", required_argument, NULL, 'p' },
                                { "server_name", required_argument, NULL, 's' },
                                { "port", required_argument, NULL, 'o' },
                                { "ip", required_argument, NULL, 'i' },
                                { "root_dir", required_argument, NULL, 'r' },
                                { "log", required_argument, NULL, 'l' },
                                { "log_file", required_argument, NULL, 'f' },
                                { "default_file", required_argument, NULL,
                                  'd' },
                                { "daemon", required_argument, NULL, 'e' },
                                { NULL, 0, NULL, 0 } };

    char ch;
    while ((ch = getopt_long(argc, argv, "", options, NULL)) != -1)
    {
        switch (ch)
        {
        case 'p':
            res->pid_file = malloc(strlen(optarg) + 1);
            strcpy(res->pid_file, optarg);
            break;
        case 's':
            res->servers->server_name = string_create(optarg, strlen(optarg));
            res->servers->server_name->size = strlen(optarg);
            break;
        case 'o':
            res->servers->port = malloc(strlen(optarg) + 1);
            strcpy(res->servers->port, optarg);
            break;
        case 'i':
            res->servers->ip = malloc(strlen(optarg) + 1);
            strcpy(res->servers->ip, optarg);
            break;
        case 'r':
            res->servers->root_dir = malloc(strlen(optarg) + 1);
            strcpy(res->servers->root_dir, optarg);
            break;
        case 'd':
            res->servers->default_file =
                realloc(res->servers->default_file, strlen(optarg) + 1);
            strcpy(res->servers->default_file, optarg);
            break;
        case 'l':
            if (strcmp(optarg, "true") == 0)
                res->log = true;
            else
                res->log = false;
            break;
        case 'f':
            res->log_file = malloc(strlen(optarg) + 1);
            strcpy(res->log_file, optarg);
            break;
        case 'e':
            if (strcmp(optarg, "start") == 0)
                res->daemon = START;
            else if (strcmp(optarg, "stop") == 0)
                res->daemon = STOP;
            else if (strcmp(optarg, "restart") == 0)
                res->daemon = RESTART;
            else
            {
                config_destroy(res);
                return NULL;
            }
            break;
        case '?':
            config_destroy(res);
            return NULL;
        default:
            config_destroy(res);
            return NULL;
        }
    }

    if (!res->pid_file)
    {
        config_destroy(res);
        return NULL;
    }

    if (res->daemon != NO_OPTION && res->log_file == NULL)
    {
        res->log_file = malloc(strlen("HTTPd.log") + 1);
        if (!res->log_file)
        {
            config_destroy(res);
            return NULL;
        }
        strcpy(res->log_file, "HTTPd.log");
    }

    if (res->daemon == STOP)
        return res;

    if (!res->servers->server_name || !res->servers->server_name->data
        || !res->servers->port || !res->servers->ip || !res->servers->root_dir)
    {
        config_destroy(res);
        return NULL;
    }

    return res;
}

/*int main(void)
{
    char *arg0 = "./config";
    char *arg1 = "--pid_file";
    char *arg2 = "pid_file";
    char *arg3 = "--server_name";
    char *arg4 = "name";
    char *arg5 = "--port";
    char *arg6 = "8080";
    char *arg7 = "--ip";
    char *arg8 = "127.0.0.1";
    char *arg9 = "--root_dir";
    char *arg10 = "/httpd";
    char *arg11 = "--log";
    char *arg12 = "true";
    char *arg13 = "--log_file";
    char *arg14 = "hmar.txt";
    char *arg15 = "--daemon";
    char *arg16 = "start";
    char *arg17 = "--default_file";
    char *arg18 = "zebi.sh";
    char *argv[] = { arg0,  arg1,  arg2,  arg3,  arg4,  arg5,
                     arg6,  arg7,  arg8,  arg9,  arg10, arg11,
                     arg12, arg15, arg16, arg17, arg18, NULL };
    struct config *test = parse_configuration(17, argv);

    if (!test)
    {
        printf("test is NULL\n");
        return 0;
    }
    printf("------CONFIG------\n");
    printf("pid_file = %s\n", test->pid_file);
    printf("log_file = %s\n", test->log_file);
    printf("log = %d\n", test->log);
    printf("daemon = %d\n", test->daemon);

    printf("-----SERVERS-----\n");
    printf("server_name = ");
    struct string *string = test->servers->server_name;
    for (size_t i = 0; i < string->size; i++)
    {
        printf("%c", string->data[i]);
    }
    printf("\n");
    printf("port = %s\n", test->servers->port);
    printf("ip = %s\n", test->servers->ip);
    printf("root_dir = %s\n", test->servers->root_dir);
    printf("default_file = %s\n", test->servers->default_file);

    config_destroy(test);
    return 0;
}*/
