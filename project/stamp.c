#include <string.h>
#include "stamp.h"

int stamp_format(time_t t, char *buf, size_t size)
{
    struct tm *tmv;

    if (buf == NULL || size == 0)
        return 1;
    buf[0] = '\0';
    if (size < STAMP_SIZE)
        return 1;
    tmv = gmtime(&t);
    if (tmv == NULL || strftime(buf, size, "%Y-%m-%d %H:%M:%S", tmv) == 0) {
        strcpy(buf, "?");
        return 1;
    }
    return 0;
}
