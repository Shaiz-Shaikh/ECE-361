# AI Usage for the Term Project (Project 31 - Weather Station)

**Tool:** Claude, used as a coding assistant and for explanations during development.

**How I used it:**

* I used Claude to understand parts of the assignment and clarify concepts such as state machines, trees, circular buffers, bit fields, and `time_t`.
* Claude helped with drafting some of the C code, unit tests, scenario files, Makefile, and SPEC.md. I worked through the implementation step by step, compiling and running the code along the way.
* I also used Claude to create a Python script that follows the specification tick by tick, to generate the expected traces for the scenarios (it is saved as tests/oracle.py).

**My contributions:**

* I ran the commands, compiled the code using `gcc -std=c11 -Wall -Wextra`, and checked the results as I worked through the project.
* I typed and ran the tests for the report, status word, and clock before the code existed (they failed), and again after the code was written (they passed).
* I ran `make test` (146 checks, 0 failures) and `make memcheck` with address and undefined behavior sanitizers.
* The expected traces for seven scenarios come from the Python script and not from my program's output, so the tests can actually fail. I worked out the expected report (scenarios/report.expected) by hand from the readings. I also checked important points by hand, including the rise, the 30th consecutive reading below the threshold, and the ACK.
* I made the Git commits myself. I did not add a Co-Authored-By line, because this file is where I record the AI use.

**One thing the tool got wrong:**
Claude's first design for the status word was missing the unacknowledged buzzer field required by the assignment. We noticed it when we compared my design with the list in the assignment. I added it as bit 6, updated SPEC.md, and reran the tests. Six scenarios failed because their expected outputs used the old layout, so I regenerated them with the script, and then all the checks passed.
