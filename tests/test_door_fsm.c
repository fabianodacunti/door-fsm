/**
 * @file test_door_fsm.c
 * @brief Tests of the automatic door state machine, run on a PC.
 *
 * @details No external dependencies: each CHECK stops the test and reports
 * the line that failed. The same tests run against both implementations.
 *
 * @author Fabiano D'Acunti
 */
#include <stdio.h>
#include <stdlib.h>

#include "door_fsm.h"
#include "fake_door_platform.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAILED: %s (line %d)\n", #cond, __LINE__);        \
            exit(EXIT_FAILURE);                                       \
        }                                                             \
    } while (0)

/* Drives the machine to a state through events, as in real use. */
static door_controller_t door_in(door_state_t target)
{
    door_controller_t door;
    door_init(&door);
    door.passage_clear = true;

    if (target != door_state_closed)
        door_dispatch(&door, door_event_open_command);          /* OPENING */
    if (target == door_state_open || target == door_state_closing)
        door_dispatch(&door, door_event_open_limit);            /* OPEN    */
    if (target == door_state_closing)
        door_dispatch(&door, door_event_close_command);         /* CLOSING */
    if (target == door_state_fault)
        door_dispatch(&door, door_event_motor_fault);           /* FAULT   */

    CHECK(door.state == target);
    fake_reset();
    return door;
}

static void test_init_starts_closed(void)
{
    door_controller_t door;
    door_init(&door);
    CHECK(door.state == door_state_closed);
}

static void test_open_command_starts_opening(void)
{
    door_controller_t door = door_in(door_state_closed);

    CHECK(door_dispatch(&door, door_event_open_command) == door_result_transitioned);
    CHECK(door.state == door_state_opening);
    CHECK(CALLS_MATCH("platform_start_opening", "platform_start_motion_timer"));
}

static void test_open_limit_stops_motor(void)
{
    door_controller_t door = door_in(door_state_opening);

    CHECK(door_dispatch(&door, door_event_open_limit) == door_result_transitioned);
    CHECK(door.state == door_state_open);
    CHECK(CALLS_MATCH("platform_stop_motor", "platform_cancel_motion_timer"));
}

static void test_close_with_passage_clear(void)
{
    door_controller_t door = door_in(door_state_open);
    door.passage_clear = true;

    CHECK(door_dispatch(&door, door_event_close_command) == door_result_transitioned);
    CHECK(door.state == door_state_closing);
    CHECK(CALLS_MATCH("platform_start_closing", "platform_start_motion_timer"));
}

static void test_close_blocked_by_guard(void)
{
    door_controller_t door = door_in(door_state_open);
    door.passage_clear = false;

    CHECK(door_dispatch(&door, door_event_close_command) == door_result_ignored);
    CHECK(door.state == door_state_open);
    CHECK(fake_call_count() == 0);
}

static void test_closed_limit_ends_closing(void)
{
    door_controller_t door = door_in(door_state_closing);

    CHECK(door_dispatch(&door, door_event_closed_limit) == door_result_transitioned);
    CHECK(door.state == door_state_closed);
    CHECK(CALLS_MATCH("platform_stop_motor", "platform_cancel_motion_timer"));
}

static void test_obstacle_reverses_in_order(void)
{
    door_controller_t door = door_in(door_state_closing);

    CHECK(door_dispatch(&door, door_event_obstacle_detected) == door_result_transitioned);
    CHECK(door.state == door_state_opening);
    /* exit of CLOSING, transition action, entry of OPENING */
    CHECK(CALLS_MATCH("platform_stop_motor", "platform_cancel_motion_timer",
                      "platform_signal_obstacle",
                      "platform_start_opening", "platform_start_motion_timer"));
}

static void test_open_command_while_closing_reverses(void)
{
    door_controller_t door = door_in(door_state_closing);

    CHECK(door_dispatch(&door, door_event_open_command) == door_result_transitioned);
    CHECK(door.state == door_state_opening);
    CHECK(CALLS_MATCH("platform_stop_motor", "platform_cancel_motion_timer",
                      "platform_start_opening", "platform_start_motion_timer"));
}

static void test_motor_fault_while_opening(void)
{
    door_controller_t door = door_in(door_state_opening);

    CHECK(door_dispatch(&door, door_event_motor_fault) == door_result_transitioned);
    CHECK(door.state == door_state_fault);
    CHECK(CALLS_MATCH("platform_stop_motor", "platform_cancel_motion_timer",
                      "platform_disable_motor", "platform_indicate_fault"));
}

static void test_motion_timeout_while_closing(void)
{
    door_controller_t door = door_in(door_state_closing);

    CHECK(door_dispatch(&door, door_event_motion_timeout) == door_result_transitioned);
    CHECK(door.state == door_state_fault);
    CHECK(CALLS_MATCH("platform_stop_motor", "platform_cancel_motion_timer",
                      "platform_disable_motor", "platform_indicate_fault"));
}

static void test_reset_blocked_while_fault_not_cleared(void)
{
    door_controller_t door = door_in(door_state_fault);
    door.fault_cleared = false;

    CHECK(door_dispatch(&door, door_event_reset) == door_result_ignored);
    CHECK(door.state == door_state_fault);
    CHECK(fake_call_count() == 0);
}

static void test_reset_reopens_after_fault_cleared(void)
{
    door_controller_t door = door_in(door_state_fault);
    door.fault_cleared = true;

    CHECK(door_dispatch(&door, door_event_reset) == door_result_transitioned);
    CHECK(door.state == door_state_opening);
    CHECK(CALLS_MATCH("platform_clear_fault", "platform_start_opening", "platform_start_motion_timer"));
}

static void test_irrelevant_events_are_ignored(void)
{
    door_controller_t door = door_in(door_state_closed);
    CHECK(door_dispatch(&door, door_event_close_command) == door_result_ignored);
    CHECK(door_dispatch(&door, door_event_obstacle_detected) == door_result_ignored);
    CHECK(door.state == door_state_closed);

    door = door_in(door_state_open);
    CHECK(door_dispatch(&door, door_event_motion_timeout) == door_result_ignored);
    CHECK(door.state == door_state_open);

    CHECK(fake_call_count() == 0);
}

static void test_invalid_arguments(void)
{
    door_controller_t door;
    door_init(&door);
    door.state = (door_state_t)99;

    CHECK(door_dispatch(NULL, door_event_open_command) == door_result_invalid_argument);
    CHECK(door_dispatch(&door, door_event_open_command) == door_result_invalid_state);
}

int main(void)
{
    static const struct { const char *name; void (*run)(void); } tests[] = {
        { "starts in CLOSED",                        test_init_starts_closed },
        { "OPEN_COMMAND starts opening",             test_open_command_starts_opening },
        { "OPEN_LIMIT stops the motor",              test_open_limit_stops_motor },
        { "closes with the passage clear",           test_close_with_passage_clear },
        { "guard blocks closing with an obstacle",   test_close_blocked_by_guard },
        { "CLOSED_LIMIT ends closing",               test_closed_limit_ends_closing },
        { "obstacle reverses in the right order",    test_obstacle_reverses_in_order },
        { "OPEN_COMMAND while closing reverses",     test_open_command_while_closing_reverses },
        { "motor fault leads to FAULT",              test_motor_fault_while_opening },
        { "motion timeout leads to FAULT",           test_motion_timeout_while_closing },
        { "RESET blocked while fault not cleared",   test_reset_blocked_while_fault_not_cleared },
        { "RESET reopens after fault cleared",       test_reset_reopens_after_fault_cleared },
        { "irrelevant events are ignored",           test_irrelevant_events_are_ignored },
        { "invalid arguments and state",             test_invalid_arguments },
    };
    const int total = (int)(sizeof tests / sizeof tests[0]);

    for (int i = 0; i < total; i++)
    {
        fake_reset();
        tests[i].run();
        printf("ok  %s\n", tests[i].name);
    }

    printf("\n%d tests passed.\n", total);
    return EXIT_SUCCESS;
}
