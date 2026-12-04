# SPEC: Weather Station (Project 31)

Device type D (monitor and logger), key K2 (temperature in 0.5 C steps),
structure S3 (circular buffer), report Q2 (top-k highest temperatures).

This file is updated as the project grows. The last section lists what is
still to be written.

## States

| State   | Level | Meaning                      |
|---------|-------|------------------------------|
| CALM    | 0     | no heat risk (initial state) |
| WATCH   | 1     | heat possible                |
| WARNING | 2     | dangerous heat               |
| SEVERE  | 3     | extreme heat                 |

## Events

The level of one reading follows the operating rules: level 3 at or above
40.0 C; level 2 at or above 35.0 C, or at or above 32.0 C with 70 %RH or more;
level 1 at or above 30.0 C; otherwise level 0. The temperature and humidity are
already rounded to 0.1 by `sensor_read` when the level is decided.

| Event   | When it happens                                                  |
|---------|------------------------------------------------------------------|
| E_L0    | a reading of level 0                                             |
| E_L1    | a reading of level 1                                             |
| E_L2    | a reading of level 2                                             |
| E_L3    | a reading of level 3                                             |
| E_LOWER | 30 readings in a row were below the level of the current state   |
| E_ACK   | the ACK switch (switch 0) changes from 0 to 1 (a press)          |

E_L0 to E_L3 are numbered 0 to 3, the same as the levels. In one tick, ACK (if
pressed) is handled first, then the event for the reading.

## Actions

A_NONE, A_BUZZER_ON (the buzzer starts sounding), A_BUZZER_OFF (the buzzer is
silenced). The buzzer is a flag kept next to the state in `fsm_t`.

## Transition table

Each box is next state / action. `fsm_step` is one lookup in this table.

| State   | E_L0            | E_L1            | E_L2                | E_L3                | E_LOWER         | E_ACK                   |
|---------|-----------------|-----------------|---------------------|---------------------|-----------------|-------------------------|
| CALM    | CALM / NONE     | WATCH / NONE    | WARNING / BUZZER_ON | SEVERE / BUZZER_ON  | CALM / NONE     | CALM / NONE             |
| WATCH   | WATCH / NONE    | WATCH / NONE    | WARNING / BUZZER_ON | SEVERE / BUZZER_ON  | CALM / NONE     | WATCH / NONE            |
| WARNING | WARNING / NONE  | WARNING / NONE  | WARNING / NONE      | SEVERE / BUZZER_ON  | WATCH / NONE    | WARNING / BUZZER_OFF    |
| SEVERE  | SEVERE / NONE   | SEVERE / NONE   | SEVERE / NONE       | SEVERE / NONE       | WARNING / NONE  | SEVERE / BUZZER_OFF     |

## State machine drawing

    Rising: a reading of a higher level takes the state straight to that level.

          E_L1               E_L2               E_L3
    CALM -------> WATCH -------> WARNING -------> SEVERE
      ^              |                |                |
      |              |  E_LOWER: 30 readings in a row   |
      +--------------+---------------+------------------+
        below the level, one level down at a time

    Also: CALM -> WARNING (E_L2), CALM -> SEVERE (E_L3), WATCH -> SEVERE (E_L3).
    Entering WARNING or SEVERE from below sounds the buzzer (A_BUZZER_ON).
    E_ACK never changes the state; in WARNING and SEVERE it silences the buzzer.

## Decisions where a rule was silent

1. **Where the event code lives.** `fsm_level` (reading to level) and
   `fsm_tick` (counter and events) are in `fsm.c`. The rule that classifies a
   reading is part of the behavior of the device, so it belongs with the
   state machine and is tested with it. `sensor.c` only talks to the hardware,
   and `main.c` stays a loop that connects the modules.
2. **ACK and a reading in the same tick.** ACK is handled first, so an alarm
   that starts in the same tick still sounds. If the reading came first, ACK
   would silence an alarm the user has not seen yet.
3. **ACK in CALM or WATCH** does nothing, because the buzzer is never sounding
   there. **ACK in WARNING or SEVERE** silences the buzzer and never changes
   the state. ACK with the buzzer already silent does nothing.
4. **A jump from CALM straight to SEVERE** (or to WARNING) is allowed and
   sounds the buzzer once.
5. **A reading at the same level as the state** is not "below" it, so it
   restarts the count of readings in a row.
6. **A reading below the level while in that level**, for example a level-2
   reading while the state is SEVERE, counts as below: it is not a rise, since
   the state is already higher. It adds one to the count of 30.
7. **Falling** is one level at a time. After 30 readings in a row below the
   level, the state drops one level and the count starts again at 0, so each
   level needs its own 30 readings (SEVERE to CALM takes at least 90 ticks).
8. **The buzzer after a fall** keeps sounding until ACK. A fall does not
   silence it.
9. **Rising into WATCH** does not sound the buzzer. Only a rise into WARNING or
   SEVERE does.
10. **Before the first line of a scenario** there is no line in force, so the
    sensor and the switches keep their starting values (23.5 C, 75 %RH,
    switches 0).
11. **Readings and thresholds.** The level is decided on the temperature and
    humidity rounded to 0.1, so a reading of 29.96 C is 30.0 C and counts as WATCH.
12. **A full store** (2048 records in the array version) stops taking records;
    the device keeps running.
13. **A bad scenario file** stops the program with a message on stderr
    (the number of the first wrong line) and exit status 1.

## record_t and the store (key K2)

`record_t` holds the reading (`reading_t`: the timestamp `t` as a `time_t`, the
temperature in C and the humidity in %RH, both floats), the state at that
moment (an int), and the status word (a `uint32_t`).

**Quantization.** The key of a record is `floor(temp * 2)`: the temperature in
steps of 0.5 C, rounded down. 21.2 C and 21.4 C both give 42. `record_compare`
compares only the keys, so two records with the same key compare as equal.

**Duplicates (a list in each tree node).** The store is a binary search tree.
Each different key is one node, and the node keeps a list of every record with
that key, in the order they arrived. A new record whose key is already in the
tree goes at the end of that node's list (the node keeps a pointer to its last
record, so this takes one step). `store_find` returns the first record of the
list, which is the earliest. The in-order walk gives the keys from low to high,
and the records of one key in arrival order. Nothing is ever thrown away.

**Why a list.** Duplicates are common here: the station reads once a second and
the temperature changes slowly, so it stays in one 0.5 C step for a long time.
The heat scenario has 121 readings but only 4 different keys. The sheet gives
three choices, and I picked the list for these reasons:

- A count in each node keeps the tree small, but it throws the records away.
  The report needs the tick and the humidity of each record, so a count is not
  enough.
- A tie-break on the timestamp keeps every record, but every reading becomes
  its own node. Equal readings then make a chain: 100 equal readings give a
  height of 100. My sorted array gave 100 for the same test, and a tie-break
  tree would too.
- A list in each node keeps every record and keeps the tree short. My test with
  100 equal readings gives a height of 1.

The cost is two kinds of node, and two `malloc` calls for a new key (the node
and its first record). A duplicate costs one. Finding a key takes at most the
height, and the height counts different keys, not readings. The list does not
fix everything: if the temperature keeps rising, new keys come in increasing
order and the tree is still a chain of different keys (my test with 100
increasing keys gives a height of 100). But there are only as many different
keys as 0.5 C steps the sensor can report, so that chain cannot keep growing
with the length of the run.

## The circular buffer (S3)

The buffer is a struct in `aux.c`. It holds a fixed array of `AUX_N` = 30
readings and two numbers, `head` and `count`. It is made with one `malloc`
(about 500 bytes) and never grows.

- `head` is the slot where the **next** reading will be written. It starts at 0.
  It is not the newest reading.
- `count` is how many readings the buffer holds. It goes up to `AUX_N` and then
  stays there.

**Newest and oldest.** I do not keep a variable for either one. Both come from
`head` and `count`, so they cannot disagree with each other.

- The newest is the slot just before `head`: `(head + AUX_N - 1) % AUX_N`.
- `aux_get(a, i, &out)` counts back from the newest: `i = 0` is the newest and
  `i = count - 1` is the oldest. The slot is `(head + AUX_N - 1 - i) % AUX_N`.
  I add `AUX_N` first because `head` is unsigned, and `head - 1 - i` would wrap
  around to a huge number when it goes below zero.
- Until the buffer is full the oldest is slot 0. When it is full the oldest is
  the slot at `head`, which is the next one to be overwritten.

**Adding.** `aux_add` copies the reading into `data[head]`, moves `head` to
`(head + 1) % AUX_N`, and adds 1 to `count` only while `count` is below
`AUX_N`. When the buffer is full this overwrites the oldest reading. Nothing is
shifted, so every add costs the same.

**Example.** After 32 adds with `AUX_N` = 30, readings 3 to 32 are in the
buffer. Reading 32 is in slot 1, `head` is 2, and `count` is 30. The newest is
slot 1 (`i = 0`) and the oldest is slot 2 (`i = 29`), which holds reading 3.
Readings 1 and 2 were overwritten.

## Status word

One `uint32_t`, packed with `set_field` and read with `get_field` (HW1).

| Bits  | Field        | Meaning                                         |
|-------|--------------|-------------------------------------------------|
| 1..0  | state        | CALM 0, WATCH 1, WARNING 2, SEVERE 3            |
| 2     | WATCH_LAMP   | 1 in state WATCH                                |
| 3     | WARNING_LAMP | 1 in state WARNING                              |
| 4     | SEVERE_LAMP  | 1 in state SEVERE                               |
| 5     | BUZZER       | 1 while the buzzer is sounding                  |
| 6     | BUZZER_UNACK | 1 from a rise into WARNING or SEVERE until ACK  |
| 31..7 | unused       | 0                                               |

Bits 5..2 are the four LEDs of the LED register (bit 0 WATCH_LAMP, bit 1
WARNING_LAMP, bit 2 SEVERE_LAMP, bit 3 BUZZER) moved up by two. For example,
SEVERE with the buzzer sounding is 0x73 (0x33 plus bit 6); WATCH is 0x05.

Bit 6 (buzzer unacknowledged) is set by a rise into WARNING or SEVERE and
cleared only by ACK. In this device only ACK silences the buzzer (a fall
does not, decision 8), so bit 6 and bit 5 are always equal. They are two
fields because the assignment lists both, and a different buzzer rule, for
example a timeout, would make them differ.

## RGB color of each state

| State   | Color  | Red | Green | Blue |
|---------|--------|-----|-------|------|
| CALM    | green  | 0   | 255   | 0    |
| WATCH   | yellow | 255 | 255   | 0    |
| WARNING | orange | 255 | 128   | 0    |
| SEVERE  | red    | 255 | 0     | 0    |

The numbers are PWM duty cycles (0 to 255) passed to `build_rgb_reg`.

## The 2038 question

A signed 32-bit `time_t` counts up to 2,147,483,647 seconds after 1 January
1970, which is 03:14:07 UTC on 19 January 2038. One second later it overflows
(undefined behavior in C) and in practice wraps to -2,147,483,648, which is
13 December 1901. My device stores `start + tick` as a `time_t` in every
reading, so after that second the timestamps would jump back to 1901, the
trace would print the wrong date, and newer records would look older than
older ones. Anything that sorts or compares by time would break. The fix is a
64-bit `time_t`, which is what this computer uses; it holds dates for about
292 billion years.

## The report (Q2)

The report shows the 5 hottest readings the station saw. I run it with
`./weather scenario.txt --report`. It runs the whole scenario first, then
prints the report once at the end. In this mode the per-tick lines are not
printed. If the scenario has an error, no report is printed.

Each line has the rank, the tick, the temperature and the humidity:

    1. tick=25 temp=36.5 rh=60.0

**What "highest" means.** I compare the temperature rounded to 0.1 C, not the
0.5 C store key. So 30.1 and 30.4 are different, even though they sit under
the same key. If two readings have the same temperature, the one with the
higher humidity comes first. If the humidity is also the same, the earlier
tick comes first.

**How many.** The number is 5, but `report_top` takes it as a parameter, so
the tests also try 1, 3, 8 and 20.

- Fewer than 5 readings: it prints all of them.
- No readings at all: it prints `no readings`. Every scenario has at least
  one reading, so only the unit test can make this case.

**How it works.** The report only uses the store through `store.h`. It calls
`store_walk`, which visits the keys from lowest to highest. While walking, it
keeps a short sorted list of the best 5 so far. A new reading is added only if
it beats the worst one in the list. This way it never needs a copy of all the
readings.

**Cost.** One walk visits every reading once. Each one costs at most 5 steps
in the list. For n readings that is about 5 x n steps, so it grows in a
straight line with n.

**Tick.** The tick is the time of the reading minus the start time of the
scenario. It is worked out when printing.

## The four states: do they fit?

I think four states are enough for this device. Each one does something
different. CALM has no lamp on. WATCH turns on one lamp. WARNING and SEVERE
turn on a lamp and sound the buzzer. The levels also match the temperature
steps of 30, 35 and 40 C, so a person can look at the state and know roughly
how hot it is. The extra rule of 32 C with 70 %RH lets humid heat count as
WARNING. I think that is good, because humid heat is harder on people than dry
heat at the same temperature.

The weak part is that WARNING and SEVERE act almost the same. Both sound the
buzzer, and only the lamp is different. Someone who only hears the buzzer
cannot tell which one it is. Another cost is that the station only drops one
level at a time, after 30 readings in a row below. So from SEVERE it can take
up to 90 readings to get back to CALM. That is slow, but it stops the lamps
from flickering when the temperature moves around a threshold. I would keep
the four states. If I changed anything, I would give SEVERE a different buzzer
sound.

## The circular buffer against a linked list

I compared my circular buffer with a linked list used as a queue. The list has
a head pointer and a tail pointer. New readings are added at the tail, and
when there are more than 30, the oldest one is removed from the head.

| Operation | Circular buffer | Linked list |
|---|---|---|
| Add a reading | one copy and one `%`, same cost every time | one `malloc`, and when full also one `free` of the oldest |
| Newest | no walking, uses `head` | no walking, uses the tail pointer |
| Oldest | no walking, uses `head` and `count` | no walking, uses the head pointer |
| The i-th reading (`aux_get`) | one calculation, same cost for any i | has to walk i nodes, so it gets slower for older readings |
| Memory | one block of 30 slots, never grows | 30 nodes, each with an extra pointer |

I chose the circular buffer. The station needs to look back over the last 30
readings, and that is the operation where the buffer is better, since it never
walks. It also does one `malloc` for the whole run, so it can fail only at the
start, not in the middle of a reading. The list is easier when the size is not
known ahead of time, but here the size is fixed at 30, so that advantage is not
needed. The buffer's weak point is that its size is fixed, so changing 30 means
changing `AUX_N` and recompiling. Its other weak point is that the `head` and
`count` arithmetic is easy to get wrong, which is why I tested the wrap around
(`test_overwrite` and `test_wrap_order`).
