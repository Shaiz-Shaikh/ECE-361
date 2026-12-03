#include <stdio.h>
#include "report.h"
#include "store.h"

static int checks = 0;
static int failed = 0;

static void check(int ok, const char *name)
{
    checks++;
    if (!ok)
        failed++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}

/* add: put a reading at time t into the store. The time is different in
   every reading of a test, so it tells the readings apart. */
static void add(store_t *s, time_t t, float temp, float rh)
{
    record_t r = {{0, 0, 0}, 0, 0};

    r.reading.t = t;
    r.reading.temp_c = temp;
    r.reading.rh_pct = rh;
    store_insert(s, &r);
}

/* order_is: 1 if the first n readings have these times, in this order */
static int order_is(const reading_t *out, const time_t *times, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        if (out[i].t != times[i])
            return 0;
    }
    return 1;
}

static void test_empty_and_null(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];

    check(report_top(s, REPORT_K, out) == 0, "an empty store gives 0");
    add(s, 1, 20.0f, 50.0f);
    check(report_top(NULL, REPORT_K, out) == 0, "a NULL store gives 0");
    check(report_top(s, REPORT_K, NULL) == 0, "a NULL out gives 0");
    check(report_top(s, 0, out) == 0, "k = 0 gives 0");
    check(report_top(s, -3, out) == 0, "a negative k gives 0");
    store_destroy(s);
}

static void test_fewer_than_k(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];
    time_t want[] = {101, 102, 100};

    add(s, 100, 20.0f, 50.0f);
    add(s, 101, 25.0f, 50.0f);
    add(s, 102, 22.0f, 50.0f);
    check(report_top(s, REPORT_K, out) == 3, "fewer than k: all 3 reported");
    check(order_is(out, want, 3), "fewer than k: best first");
    store_destroy(s);
}

static void test_exactly_k(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];
    time_t want[] = {104, 102, 100, 103, 101};

    add(s, 100, 30.0f, 50.0f);
    add(s, 101, 10.0f, 50.0f);
    add(s, 102, 40.0f, 50.0f);
    add(s, 103, 20.0f, 50.0f);
    add(s, 104, 50.0f, 50.0f);
    check(report_top(s, REPORT_K, out) == 5, "exactly k: all 5 reported");
    check(order_is(out, want, 5), "exactly k: best first");
    store_destroy(s);
}

/* eight: a store with 8 readings, temperatures 10 to 17, added scrambled.
   The time is 200 plus (temperature - 10). */
static store_t *eight(void)
{
    store_t *s = store_create();

    add(s, 203, 13.0f, 50.0f);
    add(s, 207, 17.0f, 50.0f);
    add(s, 201, 11.0f, 50.0f);
    add(s, 205, 15.0f, 50.0f);
    add(s, 200, 10.0f, 50.0f);
    add(s, 206, 16.0f, 50.0f);
    add(s, 202, 12.0f, 50.0f);
    add(s, 204, 14.0f, 50.0f);
    return s;
}

static void test_more_than_k(void)
{
    store_t *s = eight();
    reading_t out[REPORT_K];
    time_t want[] = {207, 206, 205, 204, 203};

    check(report_top(s, REPORT_K, out) == 5, "more than k: only k reported");
    check(order_is(out, want, 5), "more than k: the 5 highest, best first");
    store_destroy(s);
}

static void test_k_is_a_parameter(void)
{
    store_t *s = eight();
    reading_t out[20];
    time_t want[] = {207, 206, 205, 204, 203, 202, 201, 200};

    check(report_top(s, 3, out) == 3, "k = 3 reports 3");
    check(order_is(out, want, 3), "k = 3 gives the 3 highest");
    check(report_top(s, 1, out) == 1 && out[0].t == 207,
          "k = 1 gives the highest");
    check(report_top(s, 8, out) == 8 && order_is(out, want, 8),
          "k = 8 gives all 8, best first");
    check(report_top(s, 20, out) == 8, "k above the count reports all 8");
    store_destroy(s);
}

static void test_ties_by_humidity(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];
    time_t want[] = {301, 302, 300};

    add(s, 300, 30.0f, 40.0f);
    add(s, 301, 30.0f, 60.0f);
    add(s, 302, 30.0f, 50.0f);
    check(report_top(s, REPORT_K, out) == 3, "humidity tie: 3 reported");
    check(order_is(out, want, 3), "equal temperature: higher humidity first");
    store_destroy(s);
}

static void test_ties_by_time(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];
    time_t want[] = {303, 304, 305};

    add(s, 305, 30.0f, 50.0f);
    add(s, 303, 30.0f, 50.0f);
    add(s, 304, 30.0f, 50.0f);
    check(report_top(s, REPORT_K, out) == 3, "time tie: 3 reported");
    check(order_is(out, want, 3),
          "equal temperature and humidity: earlier time first");
    store_destroy(s);
}

/* 30.1 and 30.4 are in the same 0.5 C step (the same store key), 30.5 is in
   the next one. The report ranks on the exact temperature. */
static void test_same_step(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];
    time_t want[] = {312, 311, 310};

    add(s, 310, 30.1f, 50.0f);
    add(s, 311, 30.4f, 50.0f);
    add(s, 312, 30.5f, 50.0f);
    check(report_top(s, REPORT_K, out) == 3, "same step: 3 reported");
    check(order_is(out, want, 3),
          "same 0.5 C step: the higher exact temperature first");
    store_destroy(s);
}

/* six equal readings: the cutoff is decided by the time, so the latest is
   dropped */
static void test_cutoff_by_time(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];
    time_t want[] = {401, 402, 403, 404, 405};

    add(s, 404, 30.0f, 50.0f);
    add(s, 406, 30.0f, 50.0f);
    add(s, 401, 30.0f, 50.0f);
    add(s, 405, 30.0f, 50.0f);
    add(s, 403, 30.0f, 50.0f);
    add(s, 402, 30.0f, 50.0f);
    check(report_top(s, REPORT_K, out) == 5, "cutoff by time: 5 reported");
    check(order_is(out, want, 5),
          "cutoff by time: the 5 earliest stay, the latest is dropped");
    store_destroy(s);
}

/* six readings of the same temperature: the cutoff is decided by humidity */
static void test_cutoff_by_humidity(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];
    time_t want[] = {506, 505, 504, 503, 502};

    add(s, 503, 30.0f, 60.0f);
    add(s, 501, 30.0f, 40.0f);
    add(s, 506, 30.0f, 90.0f);
    add(s, 502, 30.0f, 50.0f);
    add(s, 505, 30.0f, 80.0f);
    add(s, 504, 30.0f, 70.0f);
    check(report_top(s, REPORT_K, out) == 5, "cutoff by humidity: 5 reported");
    check(order_is(out, want, 5),
          "cutoff by humidity: the lowest humidity is dropped");
    store_destroy(s);
}

static void test_many(void)
{
    store_t *s = store_create();
    reading_t out[REPORT_K];
    time_t want[] = {1099, 1098, 1097, 1096, 1095};
    int i;

    for (i = 0; i < 100; i++)
        add(s, 1000 + i, 20.0f + 0.1f * (float)i, 50.0f);
    check(report_top(s, REPORT_K, out) == 5, "100 readings: 5 reported");
    check(order_is(out, want, 5),
          "100 readings: the 5 hottest, best first");
    store_destroy(s);
}

int main(void)
{
    test_empty_and_null();
    test_fewer_than_k();
    test_exactly_k();
    test_more_than_k();
    test_k_is_a_parameter();
    test_ties_by_humidity();
    test_ties_by_time();
    test_same_step();
    test_cutoff_by_time();
    test_cutoff_by_humidity();
    test_many();
    printf("%d checks, %d failed\n", checks, failed);
    return failed != 0;
}
