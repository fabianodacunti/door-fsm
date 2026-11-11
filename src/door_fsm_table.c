/**
 * @file door_fsm_table.c
 * @brief Automatic door state machine implemented with transition tables.
 *
 * @details Same model, same API (door_fsm.h) and same platform operations
 * (door_platform.h) as the `switch-case` version. Only the technique
 * changes: the rules are data in two tables, and a generic dispatcher
 * interprets them.
 *
 * @author Fabiano D'Acunti
 */
#include <stddef.h>

#include "door_fsm.h"
#include "door_platform.h"

#define DOOR_STATE_COUNT  ((size_t)door_state_fault + 1U)
#define ARRAY_COUNT(a)    (sizeof(a) / sizeof((a)[0]))

/* ---- Types that describe the machine as data ------------------------ */

typedef bool (*door_guard_t)(const door_controller_t *door);
typedef void (*door_action_t)(door_controller_t *door);

typedef struct
{
    door_action_t entry;     /* NULL: no entry action         */
    door_action_t exit;      /* NULL: no exit action          */
} door_state_def_t;

typedef struct
{
    door_state_t  source;
    door_event_t  event;
    door_guard_t  guard;     /* NULL: transition always enabled */
    door_state_t  target;
    door_action_t action;    /* NULL: no transition action      */
} door_transition_def_t;

/* ---- Guards ---------------------------------------------------------- */

static bool is_passage_clear(const door_controller_t *door) { return door->passage_clear; }
static bool is_fault_cleared(const door_controller_t *door) { return door->fault_cleared; }

/* ---- Transition actions ---------------------------------------------- */

static void signal_obstacle(door_controller_t *door) { (void)door; platform_signal_obstacle(); }
static void clear_fault(door_controller_t *door)     { (void)door; platform_clear_fault(); }

/* ---- Entry and exit actions ------------------------------------------ */

static void entry_opening(door_controller_t *door)
{
    (void)door;
    platform_start_opening();
    platform_start_motion_timer();
}

static void entry_closing(door_controller_t *door)
{
    (void)door;
    platform_start_closing();
    platform_start_motion_timer();
}

static void exit_moving(door_controller_t *door)
{
    (void)door;
    platform_stop_motor();
    platform_cancel_motion_timer();
}

static void entry_fault(door_controller_t *door)
{
    (void)door;
    platform_disable_motor();
    platform_indicate_fault();
}

/* ---- State table: indexed by the state itself ------------------------ */

static const door_state_def_t door_states[DOOR_STATE_COUNT] =
{
    [door_state_closed]  = { NULL,          NULL        },
    [door_state_opening] = { entry_opening, exit_moving },
    [door_state_open]    = { NULL,          NULL        },
    [door_state_closing] = { entry_closing, exit_moving },
    [door_state_fault]   = { entry_fault,   NULL        },
};

/* ---- Transition table: one row per rule of the model ----------------- */

static const door_transition_def_t door_transitions[] =
{
 /*   source              event                         guard             target              action          */
    { door_state_closed,  door_event_open_command,      NULL,             door_state_opening, NULL            },
    { door_state_opening, door_event_open_limit,        NULL,             door_state_open,    NULL            },
    { door_state_opening, door_event_motor_fault,       NULL,             door_state_fault,   NULL            },
    { door_state_opening, door_event_motion_timeout,    NULL,             door_state_fault,   NULL            },
    { door_state_open,    door_event_close_command,     is_passage_clear, door_state_closing, NULL            },
    { door_state_closing, door_event_closed_limit,      NULL,             door_state_closed,  NULL            },
    { door_state_closing, door_event_obstacle_detected, NULL,             door_state_opening, signal_obstacle },
    { door_state_closing, door_event_open_command,      NULL,             door_state_opening, NULL            },
    { door_state_closing, door_event_motor_fault,       NULL,             door_state_fault,   NULL            },
    { door_state_closing, door_event_motion_timeout,    NULL,             door_state_fault,   NULL            },
    { door_state_fault,   door_event_reset,             is_fault_cleared, door_state_opening, clear_fault     },
};

/* ---- Public API ------------------------------------------------------ */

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

    if ((size_t)door->state >= DOOR_STATE_COUNT)
    {
        return door_result_invalid_state;
    }

    for (size_t i = 0U; i < ARRAY_COUNT(door_transitions); i++)
    {
        const door_transition_def_t *t = &door_transitions[i];

        if ((t->source != door->state) || (t->event != event))
        {
            continue;
        }

        if ((t->guard != NULL) && !t->guard(door))
        {
            continue;
        }

        /* First enabled transition: exit, action, new state, entry. */
        if (door_states[t->source].exit != NULL)
        {
            door_states[t->source].exit(door);
        }

        if (t->action != NULL)
        {
            t->action(door);
        }

        door->state = t->target;

        if (door_states[t->target].entry != NULL)
        {
            door_states[t->target].entry(door);
        }

        return door_result_transitioned;
    }

    return door_result_ignored;
}
