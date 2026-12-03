#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include <time.h>
#include "sensor.h"
#include "store.h"

#define REPORT_K 5      /* how many readings the report shows (Q2) */

/*
 * report: the k highest temperatures recorded (Q2, k = 5), each with its
 * tick and humidity. Reads the records through store.h only.
 *
 * "Higher" is decided on the temperature rounded to 0.1 C, not on the 0.5 C
 * store key. Equal temperatures: the higher humidity comes first; if that
 * is equal too, the earlier time comes first.
 */

/* report_top
 * Takes:   a store, k, and out, an array with room for k readings.
 * Does:    writes the k best readings into out, best first. With fewer than k
 *          readings in the store, writes all of them.
 * Returns: how many readings were written; 0 if the store is empty, s or
 *          out is NULL, or k is 0 or less.
 * Assumes: out has room for k readings. */
int report_top(const store_t *s, int k, reading_t *out);

/* report_print
 * Takes:   a file, the readings from report_top, how many there are (n), and
 *          the start time of the run, to turn each time into a tick.
 * Does:    prints one line per reading, best first, with its place, tick,
 *          temperature and humidity. With n == 0 it prints one line saying
 *          there are no readings. */
void report_print(FILE *out, const reading_t *r, int n, time_t start);

#endif
