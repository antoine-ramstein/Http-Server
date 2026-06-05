#include "logger.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../http/http.h"

int logger(const char *log_file, int out, enum type type, const char *buffer,
           ...)
{
    FILE *file = NULL;
    if (out == 1)
        file = stdout;
    else if (out == 2)
        return 0;
    else
    {
        file = fopen(log_file, "a");
        if (!file)
            return -1;
    }

    switch (type)
    {
    case GET:
    case HEAD: {
        struct request *req = get_request();
        if (!req)
        {
            if (!out)
                fclose(file);
            return -1;
        }

        char *date = get_time(0);
        fprintf(file, "%s [%s] received %s on '%s' from %s\n", date,
                req->serv_name, req->request_type, req->target, req->client_ip);
        free(date);
        if (!out)
            fclose(file);
        return 0;
    }
    case ERROR: {
        struct request *req = get_request();
        if (!req)
        {
            if (!out)
                fclose(file);
            return -1;
        }
        char *date = get_time(0);
        fprintf(file, "%s [%s] received Bad Request from %s\n", date,
                req->serv_name, req->client_ip);
        free(date);
        if (!out)
            fclose(file);
        return 0;
    }
    case RESPONSE: {
        struct request *req = get_request();
        struct response *resp = get_response();

        if (!req || !resp)
        {
            if (!out)
                fclose(file);
            return -1;
        }
        char *date = get_time(0);
        if (strcmp(resp->status_code, "400") == 0)
        {
            fprintf(file, "%s [%s] responding with %s to %s\n", date,
                    req->serv_name, resp->status_code, req->client_ip);
        }
        else if (strcmp(resp->status_code, "405") == 0)
        {
            fprintf(file,
                    "%s [%s] responding with %s to %s for UNKNOWN on '%s'\n",
                    date, req->serv_name, resp->status_code, req->client_ip,
                    req->target ? req->target : "");
        }
        else
        {
            fprintf(file, "%s [%s] responding with %s to %s for %s on '%s'\n",
                    date, req->serv_name, resp->status_code, req->client_ip,
                    req->request_type, req->target);
        }
        free(date);
        if (!out)
            fclose(file);
        return 0;
    }

    default: {
        va_list args;
        va_start(args, buffer);
        vfprintf(file, buffer, args);
        fprintf(file, "\n");
        va_end(args);
        if (!out)
            fclose(file);
        break;
    }
    }
    return 0;
}
