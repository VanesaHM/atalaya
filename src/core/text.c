#include "text.h"

#include <errno.h>
#include <stdlib.h>

int text_parse_positive(const char *text, unsigned long max, unsigned long *out)
{
    char *end = NULL;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);
    if (text[0] < '0' || text[0] > '9' || *end != '\0' || errno != 0 ||
        value == 0 || value > max) {
        return -1;
    }
    *out = value;
    return 0;
}
