#ifndef STAMP_H
#define STAMP_H

#include <stddef.h>
#include <time.h>

/*
 * stamp: the clock of the device is a time_t, the seconds since 1 January
 * 1970, 00:00:00 UTC. It moves one second per tick by adding 1 to the time.
 * This module prints a time the way the trace shows it, always in UTC, so
 * a trace is the same on every computer.
 */

#define STAMP_SIZE 20   /* "2026-10-06 08:00:46" and the end of the string */

/* stamp_format
 * Takes:   a time t, a buffer, and the size of the buffer.
 * Does:    writes t as "YYYY-MM-DD HH:MM:SS" in UTC.
 * Returns: 0 on success. 1 if the buffer is NULL or smaller than STAMP_SIZE
 *          (it is left as an empty string if it has room for one), or if t
 *          cannot be broken down into a date (the buffer then holds "?"). */
int stamp_format(time_t t, char *buf, size_t size);

#endif
