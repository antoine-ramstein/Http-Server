#define _POSIX_C_SOURCE 200809L

#include "http.h"

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "../config/config.h"
#include "../logger/logger.h"
#include "../utils/string/string.h"

static char *file_path = NULL;
static int content_length = 0;
static int host_valid = 0;
static int method = 0;

static struct request *r = NULL;
static struct response *resp = NULL;

static char *my_strndup(const char *s, size_t n)
{
    char *new = malloc(n + 1);
    if (new == NULL)
        return NULL;
    size_t len = 0;
    while (len < n && s[len] != '\0')
        len++;
    memcpy(new, s, len);
    new[len] = '\0';
    return new;
}

static int strcmp_n(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0')
    {
        int char_a = *a;
        int char_b = *b;

        if (char_a >= 'A' && char_a <= 'Z')
            char_a += 'a' - 'A';
        if (char_b >= 'A' && char_b <= 'Z')
            char_b += 'a' - 'A';

        if (char_a != char_b)
            return char_a - char_b;
        a++;
        b++;
    }
    return *a - *b;
}

static size_t count_char(const char *s, char c)
{
    size_t count = 0;
    while (*s)
    {
        if (*s == c)
            count++;
        s++;
    }
    return count;
}

char *get_time(int crlf)
{
    time_t now = time(NULL);
    struct tm *tm = gmtime(&now);
    char *res = malloc(64);
    if (!res)
        return NULL;
    if (crlf)
        strftime(res, 64, "Date: %a, %d %b %Y %H:%M:%S GMT\r\n", tm);
    else
        strftime(res, 64, "%a, %d %b %Y %H:%M:%S GMT", tm);
    return res;
}

static void reset(void)
{
    host_valid = 0;
    content_length = 0;
    method = 0;
    if (file_path)
    {
        free(file_path);
        file_path = NULL;
    }
    if (r)
    {
        if (r->request_type)
            free(r->request_type);
        r->request_type = NULL;
        if (r->client_ip)
            free(r->client_ip);
        r->client_ip = NULL;
        if (r->serv_name)
            free(r->serv_name);
        r->serv_name = NULL;
        r->target = NULL;
    }
    else
        r = calloc(1, sizeof(struct request));
    if (resp)
    {
        if (resp->status_code)
            free(resp->status_code);
        resp->status_code = NULL;
        if (resp->request_type)
            free(resp->request_type);
        resp->request_type = NULL;
        if (resp->client_ip)
            free(resp->client_ip);
        resp->client_ip = NULL;
        if (resp->serv_name)
            free(resp->serv_name);
        resp->serv_name = NULL;
        resp->target = NULL;
    }
    else
        resp = calloc(1, sizeof(struct response));
}

void clean_everything(void)
{
    reset();
    if (r)
    {
        free(r);
        r = NULL;
    }
    if (resp)
    {
        free(resp);
        resp = NULL;
    }
}

static int get_log_output(struct config *config)
{
    if (!config->log)
        return 2;
    if (config->daemon == NO_OPTION && !config->log_file)
        return 1;
    return 0;
}

static const char *get_status_msg(int code)
{
    switch (code)
    {
    case 400:
        return "400 Bad Request";
    case 403:
        return "403 Forbidden";
    case 404:
        return "404 Not Found";
    case 405:
        return "405 Method Not Allowed";
    case 505:
        return "505 HTTP Version Not Supported";
    default:
        return "500 Internal Server Error";
    }
}

static void free_error_path(void)
{
    if (file_path)
    {
        free(file_path);
        file_path = NULL;
    }
    if (r)
        r->target = NULL;
    if (resp)
        resp->target = NULL;
}

static char *error_handling(int code, int *error, struct config *config)
{
    *error = 1;
    int out = get_log_output(config);
    const char *status = get_status_msg(code);

    if (resp)
    {
        char code_str[4];
        sprintf(code_str, "%d", code);
        if (resp->status_code)
            free(resp->status_code);
        resp->status_code = strdup(code_str);
    }

    if (code == 400 || code == 505)
        logger(config->log_file, out, ERROR, NULL);
    else
        logger(config->log_file, out, method == 0 ? GET : HEAD, NULL);

    char *date = get_time(0);
    size_t len = strlen(status) + strlen(date) + 100;
    char *response = malloc(len);

    if (response)
    {
        sprintf(response,
                "HTTP/1.1 %s\r\nDate: %s\r\nContent-Length: 0\r\nConnection: "
                "close\r\n\r\n",
                status, date);
    }
    free(date);

    logger(config->log_file, out, RESPONSE, NULL);

    free_error_path();
    return response;
}

static int check_host(const char *line, struct config *config)
{
    if (!line || !config || !config->servers)
        return 0;

    struct string *sname = config->servers->server_name;
    if (sname && sname->data)
    {
        if (strlen(line) == sname->size
            && strncmp(line, sname->data, sname->size) == 0)
            return 1;
    }

    if (config->servers->ip && strcmp(line, config->servers->ip) == 0)
        return 1;

    if (config->servers->ip && config->servers->port)
    {
        char ip_port[256];
        int len = snprintf(ip_port, sizeof(ip_port), "%s:%s",
                           config->servers->ip, config->servers->port);
        if (len > 0 && strcmp(line, ip_port) == 0)
            return 1;
    }

    if (config->servers->ip && strcmp(config->servers->ip, "127.0.0.1") == 0)
    {
        if (strcmp(line, "localhost") == 0)
            return 1;
        if (config->servers->port)
        {
            char local_port[256];
            snprintf(local_port, sizeof(local_port), "localhost:%s",
                     config->servers->port);
            if (strcmp(line, local_port) == 0)
                return 1;
        }
    }

    return 0;
}

static char *parse_start_line(char *request, struct config *config, int *error)
{
    char *token = strtok(request, " ");
    size_t count = 0;
    struct stat st;

    while (token != NULL)
    {
        if (count == 0)
        {
            if (strcmp(token, "GET") == 0)
            {
                method = 0;
                r->request_type = strdup("GET");
                resp->request_type = strdup("GET");
            }
            else if (strcmp(token, "HEAD") == 0)
            {
                method = 1;
                r->request_type = strdup("HEAD");
                resp->request_type = strdup("HEAD");
            }
            else
            {
                return error_handling(405, error, config);
            }
        }
        else if (count == 1)
        {
            if (file_path)
            {
                free(file_path);
                file_path = NULL;
            }

            char *req_path = token;
            if (strcmp(req_path, "/") == 0)
            {
                if (config->servers->default_file == NULL)
                    return error_handling(404, error, config);
                req_path = config->servers->default_file;

                size_t len =
                    strlen(config->servers->root_dir) + strlen(req_path) + 2;
                file_path = malloc(len);
                if (!file_path)
                    return "malloc error";

                sprintf(file_path, "%s/%s", config->servers->root_dir,
                        req_path);
            }
            else if (req_path[0] == '/')
            {
                size_t len =
                    strlen(config->servers->root_dir) + strlen(req_path) + 1;
                file_path = malloc(len);
                if (!file_path)
                    return "malloc error";

                sprintf(file_path, "%s%s", config->servers->root_dir, req_path);
            }
            else
            {
                return error_handling(400, error, config);
            }

            r->target = file_path;
            resp->target = file_path;

            if (stat(file_path, &st) == -1)
                return error_handling(404, error, config);
        }
        else if (count == 2)
        {
            if (strncmp(token, "HTTP/", 5) == 0)
            {
                if (strcmp(token, "HTTP/1.1") != 0)
                    return error_handling(505, error, config);
            }
            else
            {
                return error_handling(400, error, config);
            }
        }
        else
        {
            return error_handling(400, error, config);
        }
        count++;
        token = strtok(NULL, " ");
    }

    if (count != 3)
        return error_handling(400, error, config);

    if (resp->status_code)
        free(resp->status_code);
    resp->status_code = strdup("200");

    return "HTTP/1.1 200 OK\r\n";
}

static int parse_header(char *line, struct config *config)
{
    if (count_char(line, ':') < 1)
        return 1;

    char *sep = strchr(line, ':');
    if (!sep)
        return 1;

    *sep = '\0';
    char *key = line;
    char *val = sep + 1;

    while (*val == ' ')
        val++;

    if (strcmp_n(key, "Content-Length") == 0)
    {
        content_length = atoi(val);
    }
    else if (strcmp_n(key, "Host") == 0)
    {
        host_valid = check_host(val, config);
    }
    return 0;
}

char *parse_request(char *request, struct config *config, char *client_ip)
{
    reset();

    r->client_ip = strdup(client_ip);
    resp->client_ip = strdup(client_ip);

    if (config && config->servers && config->servers->server_name)
    {
        r->serv_name = my_strndup(config->servers->server_name->data,
                                  config->servers->server_name->size);
        resp->serv_name = my_strndup(config->servers->server_name->data,
                                     config->servers->server_name->size);
    }

    int out = get_log_output(config);
    int error = 0;
    char *copy = strdup(request);
    char *current = copy;
    char *next = strstr(current, "\r\n");

    if (next)
        *next = '\0';

    char *status_line = parse_start_line(current, config, &error);
    if (error)
    {
        free(copy);
        return status_line;
    }

    if (next)
        current = next + 2;

    int finished = 0;
    while ((next = strstr(current, "\r\n")))
    {
        int len = next - current;
        if (len == 0)
        {
            finished = 1;
            *next = '\0';
            current = next + 2;
            break;
        }

        *next = '\0';
        if (parse_header(current, config) != 0)
        {
            free(copy);
            return error_handling(400, &error, config);
        }
        current = next + 2;
    }

    if (host_valid == 0)
    {
        free(copy);
        return error_handling(400, &error, config);
    }
    if (!finished)
    {
        free(copy);
        return error_handling(400, &error, config);
    }

    logger(config->log_file, out, method == 0 ? GET : HEAD, NULL);

    struct stat st;
    if (stat(file_path, &st) == -1)
    {
        free(copy);
        if (errno == EACCES)
            return error_handling(403, &error, config);
        return error_handling(404, &error, config);
    }

    char *date = get_time(1);
    size_t size = strlen(status_line) + strlen(date) + 100;
    char *res = malloc(size);

    if (res)
        sprintf(res, "%s%sContent-Length: %ld\r\nConnection: close\r\n\r\n",
                status_line, date, st.st_size);

    free(copy);
    free(date);
    logger(config->log_file, out, RESPONSE, NULL);
    return res;
}

char *get_file_path(void)
{
    return file_path;
}

int get_method(void)
{
    return method;
}

struct request *get_request(void)
{
    return r;
}

struct response *get_response(void)
{
    return resp;
}
