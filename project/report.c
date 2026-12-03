#include <math.h>
#include "report.h"

/* top_t: what the walk carries along: the list being built (best),
   how many places it has (k), and how many are filled so far (n). */
typedef struct {
    reading_t *best;
    int k;
    int n;
} top_t;

/* tenths: a number as a whole number of tenths, so 21.3 becomes 213.
   Whole numbers can be compared with == exactly, floats cannot. */
static long tenths(float x)
{
    return lroundf(x * 10.0f);
}

/* better: 1 if reading a goes before reading b in the report: the higher
   temperature, then the higher humidity, then the earlier time. */
static int better(const reading_t *a, const reading_t *b)
{
    if (tenths(a->temp_c) != tenths(b->temp_c))
        return tenths(a->temp_c) > tenths(b->temp_c);
    if (tenths(a->rh_pct) != tenths(b->rh_pct))
        return tenths(a->rh_pct) > tenths(b->rh_pct);
    return a->t < b->t;
}

/* visit: store_walk calls this for every record. If the reading belongs in
   the best list, it goes into its place and the worst one falls off. */
static void visit(const record_t *rec, void *arg)
{
    top_t *top = arg;
    const reading_t *r = &rec->reading;
    int i;

    /* the list is full and r is not better than its worst: skip r */
    if (top->n == top->k && !better(r, &top->best[top->k - 1]))
        return;
    if (top->n < top->k)
        top->n++;
    /* r starts at the last place (a full list loses its worst one here) and
       moves up past every reading it beats */
    i = top->n - 1;
    while (i > 0 && better(r, &top->best[i - 1])) {
        top->best[i] = top->best[i - 1];
        i--;
    }
    top->best[i] = *r;
}

int report_top(const store_t *s, int k, reading_t *out)
{
    top_t top;

    if (s == NULL || out == NULL || k <= 0)
        return 0;
    top.best = out;
    top.k = k;
    top.n = 0;
    store_walk(s, visit, &top);
    return top.n;
}

void report_print(FILE *out, const reading_t *r, int n, time_t start)
{
    int i;

    if (out == NULL)
        return;
    if (n <= 0) {
        fprintf(out, "no readings\n");
        return;
    }
    for (i = 0; i < n; i++)
        fprintf(out, "%d. tick=%ld temp=%.1f rh=%.1f\n", i + 1,
                (long)(r[i].t - start), r[i].temp_c, r[i].rh_pct);
}
