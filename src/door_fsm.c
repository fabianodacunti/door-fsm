/**
 * @file door_fsm.c
 * @brief Automatic door state machine implemented with `switch-case`.
 *
 * @details The dispatcher selects the current state with a `switch` and tests
 * the event of each transition with `if`. Entry and exit actions live in
 * door_entry() and door_exit(); door_transition() runs them in order.
 *
 * @author Fabiano D'Acunti
 */
#include <stddef.h>

#include "door_fsm.h"
#include "door_platform.h"

/** Transition actions: each transition names its own. */
typedef enum
{
    door_action_none,
    door_action_signal_obstacle,
    door_action_clear_fault
} door_action_t;

static void door_entry(door_state_t state)
{
    switch (state)
    {
        case door_state_opening:
            platform_start_opening();
            platform_start_motion_timer();
            break;

        case door_state_closing:
            platform_start_closing();
            platform_start_motion_timer();
            break;

        case door_state_fault:
            platform_disable_motor();
            platform_indicate_fault();
            break;

        case door_state_closed:
        case door_state_open:
            break;
    }
}

static void door_exit(door_state_t state)
{
    switch (state)
    {
        case door_state_opening:
        case door_state_closing:
            platform_stop_motor();
            platform_cancel_motion_timer();
            break;

        case door_state_closed:
        case door_state_open:
        case door_state_fault:
            break;
    }
}

static void door_run_action(door_action_t action)
{
    switch (action)
    {
        case door_action_signal_obstacle:
            platform_signal_obstacle();
            break;

        case door_action_clear_fault:
            platform_clear_fault();
            break;

        case door_action_none:
            break;
    }
}

/** Order: exit of the current state, transition action, new state, entry. */
static door_result_t door_transition(door_controller_t *door,
                                     door_state_t next_state,
                                     door_action_t action)
{
    door_exit(door->state);
    door_run_action(action);
    door->state = next_state;
    door_entry(next_state);

    return door_result_transitioned;
}

void door_init(door_controller_t *door)
{
    if (door == NULL)
    {
        return;
    }

    door->state = door_state_closed;
    door->passage_clear = false;
    door->fault_cleared = false;
}

door_result_t door_dispatch(door_controller_t *door, door_event_t event)
{
    if (door == NULL)
    {
        return door_result_invalid_argument;
    }

    switch (door->state)
    {
        case door_state_closed:
            if (event == door_event_open_command)
            {
                return door_transition(door, door_state_opening, door_action_none);
            }
            break;

        case door_state_opening:
            if (event == door_event_open_limit)
            {
                return door_transition(door, door_state_open, door_action_none);
            }
            if (event == door_event_motor_fault || event == door_event_motion_timeout)
            {
                return door_transition(door, door_state_fault, door_action_none);
            }
            break;

        case door_state_open:
            if (event == door_event_close_command && door->passage_clear)
            {
                return door_transition(door, door_state_closing, door_action_none);
            }
            break;

        case door_state_closing:
            if (event == door_event_closed_limit)
            {
                return door_transition(door, door_state_closed, door_action_none);
            }
            if (event == door_event_obstacle_detected)
            {
                return door_transition(door, door_state_opening, door_action_signal_obstacle);
            }
            if (event == door_event_open_command)
            {
                return door_transition(door, door_state_opening, door_action_none);
            }
            if (event == door_event_motor_fault || event == door_event_motion_timeout)
            {
                return door_transition(door, door_state_fault, door_action_none);
            }
            break;

        case door_state_fault:
            if (event == door_event_reset && door->fault_cleared)
            {
                return door_transition(door, door_state_opening, door_action_clear_fault);
            }
            break;

        default:
            /* Corrupted state value: not part of the model. */
            return door_result_invalid_state;
    }

    return door_result_ignored;
}
