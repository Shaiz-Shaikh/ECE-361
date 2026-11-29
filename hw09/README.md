# HW09: a hash table with separate chaining

## Build and test

- `make` builds `ht.o`.
- `make test` builds and runs `tests/test_ht`. It prints PASS or FAIL for each check and exits with a nonzero status if any check fails.
- `make memcheck` runs the same tests with the address and undefined behavior sanitizers.
- `make leaks` runs the tests under `leaks` (macOS).
- `make clean` removes the built files.

## Table 2: why row 3 gives 10 and why 1009 buckets fix it

Row 3 gives 10 because every key is a multiple of 10 and 1000 is too, so `key % 1000` can only be 0, 10, 20, up to 990, which is just 100 of the 1000 buckets, and the 1000 keys pile up 10 in each one. 1009 fixes it because 1009 has no factor in common with 10, so the 1000 multiples of 10 all land in different buckets and the longest chain is 1.
