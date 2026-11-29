#include <stdlib.h>
#include "ht.h"

/* node: one key in a chain: the key, how many times it was added, and
 * the next node in the same bucket. */
struct node {
    int key;
    size_t count;
    struct node *next;
};

/* ht: an array of nbuckets chain heads (NULL = empty chain), and how
 * many different keys the table holds. */
struct ht {
    struct node **buckets;
    size_t nbuckets;
    size_t size;
};

ht_t *ht_create(size_t nbuckets)
{
    ht_t *t;

    if (nbuckets == 0)
        return NULL;
    t = malloc(sizeof *t);
    if (t == NULL)
        return NULL;
    t->buckets = calloc(nbuckets, sizeof *t->buckets);
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }
    t->nbuckets = nbuckets;
    t->size = 0;
    return t;
}

void ht_destroy(ht_t *t)
{
    size_t i;
    struct node *n;
    struct node *next;

    if (t == NULL)
        return;
    for (i = 0; i < t->nbuckets; i++) {
        n = t->buckets[i];
        while (n != NULL) {
            next = n->next;         /* save it before the free */
            free(n);
            n = next;
        }
    }
    free(t->buckets);
    free(t);
}

int ht_add(ht_t *t, int key)
{
    size_t b;
    struct node *n;

    if (t == NULL)
        return -1;
    b = (size_t)key % t->nbuckets;
    for (n = t->buckets[b]; n != NULL; n = n->next) {
        if (n->key == key) {
            n->count++;
            return 0;
        }
    }
    n = malloc(sizeof *n);
    if (n == NULL)
        return -1;
    n->key = key;
    n->count = 1;
    n->next = t->buckets[b];
    t->buckets[b] = n;
    t->size++;
    return 0;
}

size_t ht_count(const ht_t *t, int key)
{
    const struct node *n;

    if (t == NULL)
        return 0;
    for (n = t->buckets[(size_t)key % t->nbuckets]; n != NULL; n = n->next) {
        if (n->key == key)
            return n->count;
    }
    return 0;
}

size_t ht_size(const ht_t *t)
{
    return t == NULL ? 0 : t->size;
}

size_t ht_longest_chain(const ht_t *t)
{
    size_t i;
    size_t len;
    size_t longest = 0;
    const struct node *n;

    if (t == NULL)
        return 0;
    for (i = 0; i < t->nbuckets; i++) {
        len = 0;
        for (n = t->buckets[i]; n != NULL; n = n->next)
            len++;
        if (len > longest)
            longest = len;
    }
    return longest;
}
