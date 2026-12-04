#include <stdio.h>
#include <string.h>
#include "stamp.h"

#define START 1791273600        /* 2026-10-06 08:00:00 UTC */

static int checks = 0;
static int failed = 0;

static void check(int ok, const char *name)
{
    checks++;
    if (!ok)
        failed++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}

/* said: what stamp_format writes for the time t */
static const char *said(time_t t)
{
    static char buf[STAMP_SIZE];

    stamp_format(t, buf, sizeof buf);
    return buf;
}

static void test_start_and_ticks(void)
{
    check(strcmp(said(START), "2026-10-06 08:00:00") == 0,
          "the start time prints as given");
    check(strcmp(said(START + 1), "2026-10-06 08:00:01") == 0,
          "one second later");
    check(strcmp(said(START + 59), "2026-10-06 08:00:59") == 0,
          "59 seconds later");
    check(strcmp(said(START + 60), "2026-10-06 08:01:00") == 0,
          "60 seconds later: the minute changes");
    check(strcmp(said(START + 3600), "2026-10-06 09:00:00") == 0,
          "one hour later");
}

static void test_midnight(void)
{
    check(strcmp(said(1791331199), "2026-10-06 23:59:59") == 0,
          "23:59:59 prints as itself");
    check(strcmp(said(1791331199 + 1), "2026-10-07 00:00:00") == 0,
          "one second after 23:59:59 is 00:00:00 on the next day");
    check(strcmp(said(1798761599 + 1), "2027-01-01 00:00:00") == 0,
          "31 December to 1 January: the year changes");
}

static void test_february(void)
{
    check(strcmp(said(1803859199), "2027-02-28 23:59:59") == 0,
          "28 February 2027, 23:59:59");
    check(strcmp(said(1803859199 + 1), "2027-03-01 00:00:00") == 0,
          "28 February to 1 March 2027 (not a leap year)");
    check(strcmp(said(1835395199 + 1), "2028-02-29 00:00:00") == 0,
          "28 February to 29 February 2028 (a leap year)");
}

static void test_2038(void)
{
    check(strcmp(said(2147483647), "2038-01-19 03:14:07") == 0,
          "19 January 2038 03:14:07, the last second of a 32-bit time_t");
    check(strcmp(said((time_t)2147483647 + 1), "2038-01-19 03:14:08") == 0,
          "one second later: still right with a 64-bit time_t");
}

static void test_bad_input(void)
{
    char small[10];
    char buf[STAMP_SIZE];

    check(stamp_format((time_t)1 << 62, buf, sizeof buf) == 1
          && strcmp(buf, "?") == 0,
          "a time that cannot be broken down gives 1 and ?");
    check(stamp_format(START, small, sizeof small) == 1 && small[0] == '\0',
          "a buffer that is too small gives 1 and an empty string");
    check(stamp_format(START, NULL, 20) == 1, "a NULL buffer gives 1");
    check(stamp_format(START, buf, 0) == 1, "a buffer of size 0 gives 1");
    check(stamp_format(START, buf, sizeof buf) == 0, "a good call gives 0");
}

int main(void)
{
    test_start_and_ticks();
    test_midnight();
    test_february();
    test_2038();
    test_bad_input();
    printf("%d checks, %d failed\n", checks, failed);
    return failed != 0;
}
