#include "string.h"

#include <stdlib.h>
#include <string.h>

struct string *string_create(const char *str, size_t size)
{
    struct string *res = malloc(sizeof(struct string));
    if (!res)
        return NULL;
    res->size = size;
    res->data = malloc(sizeof(char) * size);
    if (!res->data)
    {
        free(res);
        return NULL;
    }

    memcpy(res->data, str, size);
    return res;
}

int string_compare_n_str(const struct string *str1, const char *str2, size_t n)
{
    int res = memcmp(str1->data, str2, n);
    return res;
}

void string_concat_str(struct string *str, const char *to_concat, size_t size)
{
    if (size == 0)
        return;

    size_t new_size = size + str->size;
    char *temp = realloc(str->data, sizeof(char) * new_size);
    if (!temp)
        return;
    memcpy(temp + str->size, to_concat, size);
    str->data = temp;
    str->size = new_size;
}

void string_destroy(struct string *str)
{
    free(str->data);
    free(str);
}

/*int main(void)
{
    char *str = "caca";
    size_t size = 4;
    struct string *res = string_create(str, size);
    if (memcmp(res->data, str, size) == 0 && res->size == size)
        printf("ça marche\n");
    else
    {
        printf("ça marche pas htay\n");
    }
    char *str2 = "ca";
    int cmp = string_compare_n_str(res, str2, 2);
    if (cmp != 0)
        printf("cmp nope\n");
    else
    {
        printf("cmp oui\n");
    }

    char *to_concat = "pipi";
    string_concat_str(res, to_concat, 4);
    for (size_t i = 0; i < res->size; i++)
    {
        printf("%c", res->data[i]);
    }
    printf("\n");

    string_destroy(res);
    return 0;
}*/
