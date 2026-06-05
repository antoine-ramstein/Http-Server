#ifndef HTTP_H
#define HTTP_H

#include "../config/config.h"

struct request
{
    char *serv_name; //
    char *client_ip;
    char *request_type; //
    char *target; //
};

struct response
{
    char *serv_name; //
    char *status_code;
    char *client_ip;
    char *request_type; //
    char *target; //
};

char *parse_request(char *request, struct config *config, char *client_ip);
char *get_file_path(void);
int get_method(void);
char *get_time(int crlf);
struct request *get_request(void);
struct response *get_response(void);
void clean_everything(void);

#endif /* ! HTTP_H */
