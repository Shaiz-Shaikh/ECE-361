#include <stdio.h>
#include "bits.h"
#include "fsm.h"

static int checks = 0;
static int failed = 0;

static void check(int ok, const char *name)
{
    checks++;
    if (!ok)
        failed++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}

/* status_of: the status word of a state machine in this state, with the
   buzzer on or off */
static uint32_t status_of(fsm_state_t state, int buzzer)
{
    fsm_t f;

    fsm_init(&f);
    f.state = state;
    f.buzzer = buzzer;
    return fsm_status(&f);
}

/* fields_ok: 1 if every field of the word comes back as it was packed */
static int fields_ok(fsm_state_t state, int buzzer)
{
    uint32_t w = status_of(state, buzzer);

    return get_field(w, 0, 2) == (uint32_t)state
        && get_field(w, 2, 1) == (uint32_t)(state == WATCH)
        && get_field(w, 3, 1) == (uint32_t)(state == WARNING)
        && get_field(w, 4, 1) == (uint32_t)(state == SEVERE)
        && get_field(w, 5, 1) == (uint32_t)buzzer
        && get_field(w, 6, 1) == (uint32_t)buzzer;
}

static void test_fields(void)
{
    char name[64];
    int s;
    int b;

    for (s = 0; s < N_FSM_STATES; s++) {
        for (b = 0; b <= 1; b++) {
            snprintf(name, sizeof name, "%s, buzzer %s: every field unpacks",
                     fsm_state_name((fsm_state_t)s), b ? "on" : "off");
            check(fields_ok((fsm_state_t)s, b), name);
        }
    }
}

static void test_unused_bits(void)
{
    int ok = 1;
    int s;
    int b;

    for (s = 0; s < N_FSM_STATES; s++) {
        for (b = 0; b <= 1; b++) {
            if (get_field(status_of((fsm_state_t)s, b), 7, 25) != 0)
                ok = 0;
        }
    }
    check(ok, "unused bits 31..7 are 0 in all 8 words");
}

static void test_known_values(void)
{
    check(status_of(CALM, 0) == 0x00, "CALM is 0x00");
    check(status_of(WATCH, 0) == 0x05, "WATCH is 0x05");
    check(status_of(SEVERE, 0) == 0x13, "SEVERE, buzzer off is 0x13");
    check(status_of(WARNING, 1) == 0x6a, "WARNING, buzzer on is 0x6a");
    check(status_of(SEVERE, 1) == 0x73, "SEVERE, buzzer on is 0x73");
}

static void test_unacknowledged(void)
{
    fsm_t f;

    fsm_init(&f);
    fsm_tick(&f, 36.0f, 60.0f, 0);
    check(get_field(fsm_status(&f), 6, 1) == 1,
          "a rise into WARNING sets bit 6");
    fsm_tick(&f, 36.0f, 60.0f, 1);
    check(get_field(fsm_status(&f), 6, 1) == 0, "ACK clears bit 6");
}

int main(void)
{
    test_fields();
    test_unused_bits();
    test_known_values();
    test_unacknowledged();
    printf("%d checks, %d failed\n", checks, failed);
    return failed != 0;
}
