#include <stdio.h>
#include <string.h>

char *req(void)
{
    return "GET / HTTP/1.1\r\nContent-length: 45\r\nHost: "
           "localhost:8080\r\n\r\nj'aime le c";
}

int main(void)
{
    char *current = strdup(req());
    char *next;
    int headers_finished = 0;

    while ((next = strstr(current, "\r\n")))
    {
        int len = next - current;

        if (len == 0)
        {
            headers_finished = 1;
            *next = '\0';
            current = next + 2;
            break;
        }

        *next = '\0';
        printf("Ligne: %s\n", current);
        current = next + 2;
    }

    if (headers_finished)
    {
        printf("headers parsed succesfuly.\n");
        if (*current != '\0')
        {
            printf("Body: %s\n", current);
        }
        else
        {
            printf("Body empty\n");
        }
    }
    else
    {
        printf("Error mauvaise requete\n");
    }
    return 0;
}
