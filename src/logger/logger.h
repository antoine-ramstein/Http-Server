#ifndef LOGGER_H
#define LOGGER_H

#include <stdarg.h>

enum type
{
    GET,
    HEAD,
    ERROR,
    RESPONSE,
    REGULAR
};

int logger(const char *log_file, int out, enum type, const char *buffer, ...);

#endif /* ! LOGGER_H */
