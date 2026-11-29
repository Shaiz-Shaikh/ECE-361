# AI usage for HW9

**Tool:** Claude (chat), used step by step while I did the homework.

**What I used it for:**
- To explain what the homework was asking: what a hash table with separate
  chaining is, what a bucket and a chain are, and why a new key goes at the
  front of its chain.
- Claude helped in drafting the C code (ht.h, ht.c, tests/test_ht.c, the Makefile)
  and explained each part. I typed it into the terminal in small pieces,
  compiled it, ran it, and read the output after every step.

**What I did myself:**
- After every piece I checked the line count with wc -l and compiled it.
  The counts matched, and the final build has no warnings.
- I ran make test (32 checks, 0 failed), make memcheck (no sanitizer report)
  and make leaks (0 leaks for 0 total leaked bytes).
- The expected numbers for the four rows of Table 2 (100, 1, 10, 1) come
  from the handout, not from what the code printed, and all four pass.

**One thing the model got wrong:** I did not find anything in this homework.
Every line count and test result Claude told me to expect matched what I
saw.
