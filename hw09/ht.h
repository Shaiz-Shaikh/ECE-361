#ifndef HT_H
#define HT_H

#include <stddef.h>

/* ht: a hash table that counts how many times each key was added.
 * Separate chaining: each bucket is a linked list of the keys that land
 * in it. Keys are never negative. */

typedef struct ht ht_t;                 /* opaque */

/* ht_create
 * Takes:   the number of buckets.
 * Returns: a new, empty table with that many empty buckets; NULL if
 *          nbuckets is 0 or memory runs out (and nothing is leaked).
 * Assumes: nothing. */
ht_t *ht_create(size_t nbuckets);

/* ht_destroy
 * Takes:   a table from ht_create.
 * Does:    frees every node, the bucket array, and the table.
 *          NULL does nothing.
 * Assumes: t is not used afterwards. */
void ht_destroy(ht_t *t);

/* ht_add
 * Takes:   a table and a key.
 * Does:    counts one more of key. The key's bucket is key % nbuckets.
 *          If the key is already in that chain, its count goes up by 1.
 *          Otherwise a new node with count 1 goes at the front of the chain.
 * Returns: 0 on success; -1 and the table is unchanged if t is NULL or
 *          memory runs out.
 * Assumes: key is not negative. */
int ht_add(ht_t *t, int key);

/* ht_count
 * Takes:   a table and a key.
 * Returns: how many times key was added; 0 if never, or if t is NULL.
 * Assumes: key is not negative. */
size_t ht_count(const ht_t *t, int key);

/* ht_size
 * Takes:   a table.
 * Returns: the number of different keys in it; 0 for NULL. */
size_t ht_size(const ht_t *t);

/* ht_longest_chain
 * Takes:   a table.
 * Returns: the number of nodes in the longest chain; 0 for an empty table
 *          or NULL. */
size_t ht_longest_chain(const ht_t *t);

#endif
