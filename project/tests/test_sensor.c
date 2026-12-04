#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include "iom361_r4.h"
#include "sensor.h"

static int checks = 0;
static int failed = 0;
static uint32_t *base;

static void check(int ok, const char *name)
{
    checks++;
    if (!ok)
        failed++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}

/* close_to: 1 if a and b are the same to within 0.001 */
static int close_to(float a, float b)
{
    return fabsf(a - b) < 0.001f;
}

/* read_at: set the world to this temperature and humidity, then read once */
static int read_at(float temp, float rh, reading_t *r)
{
    _iom361_set_sensor1(temp, rh);
    return sensor_read(base, 1000, r);
}

/* The formulas: Temp = (ST / 2**20) * 200 - 50 and Humidity = (SRH / 2**20) *
   100. 0 C is ST = 262144 and 100 C is ST = 786432, both exact. 30.0 C is
   ST = 419430.4, so the register holds 419430 and converts back to 29.99996:
   the reading must round it to 30.0. */
static void test_conversion(void)
{
    reading_t r;

    check(read_at(0.0f, 50.0f, &r) == 0 && close_to(r.temp_c, 0.0f),
          "0 C reads 0.0");
    check(read_at(100.0f, 50.0f, &r) == 0 && close_to(r.temp_c, 100.0f),
          "100 C reads 100.0");
    check(read_at(30.0f, 50.0f, &r) == 0 && close_to(r.temp_c, 30.0f),
          "30.0 C (the WATCH threshold) reads 30.0, not 29.99996");
    check(read_at(32.0f, 70.0f, &r) == 0 && close_to(r.temp_c, 32.0f)
          && close_to(r.rh_pct, 70.0f),
          "32.0 C and 70 %RH (the combined threshold) read 32.0 and 70.0");
    check(read_at(91.0f, 50.0f, &r) == 0 && close_to(r.temp_c, 91.0f),
          "91.0 C reads 91.0 (the register gives 90.99998)");
    check(read_at(-10.0f, 50.0f, &r) == 0 && close_to(r.temp_c, -10.0f),
          "-10.0 C reads -10.0");
    check(read_at(25.0f, 0.0f, &r) == 0 && close_to(r.rh_pct, 0.0f),
          "0 %RH reads 0.0");
    check(read_at(25.0f, 100.0f, &r) == 0 && close_to(r.rh_pct, 100.0f),
          "100 %RH reads 100.0");
}

static void test_rounding(void)
{
    reading_t r;

    check(read_at(21.34f, 50.0f, &r) == 0 && close_to(r.temp_c, 21.3f),
          "21.34 C rounds down to 21.3");
    check(read_at(21.37f, 50.0f, &r) == 0 && close_to(r.temp_c, 21.4f),
          "21.37 C rounds up to 21.4");
    check(read_at(25.0f, 45.26f, &r) == 0 && close_to(r.rh_pct, 45.3f),
          "45.26 %RH rounds to 45.3");
}

static void test_timestamp(void)
{
    reading_t r;

    _iom361_set_sensor1(25.0f, 40.0f);
    check(sensor_read(base, 123456789, &r) == 0 && r.t == 123456789,
          "the reading carries the timestamp it was given");
}

static void test_errors(void)
{
    reading_t r = {7, -1.0f, -2.0f};
    uint32_t wrong[8] = {0};

    check(sensor_read(NULL, 1, &r) == 1, "a NULL base gives 1");
    check(sensor_read(base, 1, NULL) == 1, "a NULL reading gives 1");
    check(sensor_read(wrong, 1, &r) != 0, "a wrong base gives an error");
    check(r.t == 7 && close_to(r.temp_c, -1.0f) && close_to(r.rh_pct, -2.0f),
          "after the errors, the reading is unchanged");
}

int main(void)
{
    int rc;

    base = iom361_initialize(1, 4, &rc);
    if (base == NULL) {
        fprintf(stderr, "iom361_initialize failed: %d\n", rc);
        return 1;
    }
    iom361_set_display(false);
    test_conversion();
    test_rounding();
    test_timestamp();
    test_errors();
    printf("%d checks, %d failed\n", checks, failed);
    return failed != 0;
}
