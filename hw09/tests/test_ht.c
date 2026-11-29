/* test_ht.c: tests for the ht ADT. Prints PASS or FAIL for each check,
 * and exits with a nonzero status if any check failed.
 * Build and run with: make test */

#include <stdio.h>
#include "ht.h"

static int checks = 0;
static int failed = 0;

/* check: counts one check and prints PASS or FAIL with its name */
static void check(int ok, const char *name)
{
    checks++;
    if (ok) {
        printf("PASS %s\n", name);
    } else {
        failed++;
        printf("FAIL %s\n", name);
    }
}

/* test_create: 0 buckets gives NULL; an empty table has nothing in it. */
static void test_create(void)
{
    ht_t *t;

    check(ht_create(0) == NULL, "0 buckets gives NULL");

    t = ht_create(10);
    check(t != NULL, "10 buckets gives a table");
    check(ht_size(t) == 0, "an empty table has size 0");
    check(ht_longest_chain(t) == 0, "an empty table has longest chain 0");
    check(ht_count(t, 7) == 0, "an empty table counts 0 for any key");
    ht_destroy(t);
}

/* test_one_key: one key added three times gives count 3 and size 1. */
static void test_one_key(void)
{
    ht_t *t = ht_create(10);

    check(ht_add(t, 7) == 0, "first add of 7 returns 0");
    check(ht_add(t, 7) == 0, "second add of 7 returns 0");
    check(ht_add(t, 7) == 0, "third add of 7 returns 0");
    check(ht_count(t, 7) == 3, "7 added three times counts 3");
    check(ht_size(t) == 1, "one different key gives size 1");
    check(ht_longest_chain(t) == 1, "one key gives longest chain 1");
    ht_destroy(t);
}

/* test_same_bucket: 5 and 15 land in the same bucket with 10 buckets. */
static void test_same_bucket(void)
{
    ht_t *t = ht_create(10);

    ht_add(t, 5);
    ht_add(t, 15);
    ht_add(t, 5);
    check(ht_count(t, 5) == 2, "5 counts 2 in a shared bucket");
    check(ht_count(t, 15) == 1, "15 counts 1 in a shared bucket");
    check(ht_count(t, 25) == 0, "25, never added, counts 0");
    check(ht_size(t) == 2, "two different keys give size 2");
    check(ht_longest_chain(t) == 2, "5 and 15 make a chain of 2");
    ht_destroy(t);
}

/* test_many: keys 1 to 1000, each added once, each counted once. */
static void test_many(void)
{
    ht_t *t = ht_create(10);
    int k;
    int all_added = 1;
    int all_once = 1;

    for (k = 1; k <= 1000; k++) {
        if (ht_add(t, k) != 0)
            all_added = 0;
    }
    for (k = 1; k <= 1000; k++) {
        if (ht_count(t, k) != 1)
            all_once = 0;
    }
    check(all_added, "1 to 1000: every add returns 0");
    check(all_once, "1 to 1000: every key counts 1");
    check(ht_count(t, 1001) == 0, "1001, never added, counts 0");
    check(ht_size(t) == 1000, "1 to 1000: size is 1000");
    ht_destroy(t);
}

/* longest_for: adds the keys first, first + step, first + 2*step, ...
 * (n keys) to a table with nbuckets buckets; returns its longest chain. */
static size_t longest_for(size_t nbuckets, int first, int step, int n)
{
    ht_t *t = ht_create(nbuckets);
    size_t longest;
    int i;

    for (i = 0; i < n; i++)
        ht_add(t, first + i * step);
    longest = ht_longest_chain(t);
    ht_destroy(t);
    return longest;
}

/* test_table2: the four rows of Table 2 in the handout. */
static void test_table2(void)
{
    check(longest_for(10, 1, 1, 1000) == 100, "row 1: 1..1000, 10 buckets: 100");
    check(longest_for(1000, 1, 1, 1000) == 1, "row 2: 1..1000, 1000 buckets: 1");
    check(longest_for(1000, 10, 10, 1000) == 10, "row 3: 10..10000, 1000 buckets: 10");
    check(longest_for(1009, 10, 10, 1000) == 1, "row 4: 10..10000, 1009 buckets: 1");
}

/* test_null: NULL arguments must not crash. */
static void test_null(void)
{
    check(ht_add(NULL, 1) == -1, "add to a NULL table returns -1");
    check(ht_count(NULL, 1) == 0, "count in a NULL table is 0");
    check(ht_size(NULL) == 0, "size of a NULL table is 0");
    check(ht_longest_chain(NULL) == 0, "longest chain of a NULL table is 0");
    ht_destroy(NULL);
    check(1, "destroying NULL does nothing");
}

/* test_destroy_full: full tables are destroyed, including one bucket
 * holding every key (a single chain of 500). */
static void test_destroy_full(void)
{
    ht_t *a = ht_create(1);
    ht_t *b = ht_create(97);
    int k;

    for (k = 0; k < 500; k++) {
        ht_add(a, k);
        ht_add(b, k);
        ht_add(b, k);
    }
    check(ht_longest_chain(a) == 500, "one bucket: a single chain of 500");
    check(ht_count(b, 123) == 2, "97 buckets: a key added twice counts 2");
    ht_destroy(a);
    ht_destroy(b);
    check(1, "full tables were destroyed");
}

int main(void)
{
    test_create();
    test_one_key();
    test_same_bucket();
    test_many();
    test_table2();
    test_null();
    test_destroy_full();

    printf("%d checks, %d failed\n", checks, failed);
    return failed != 0;
}
