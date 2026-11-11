/**
 * @file door_fsm.h
 * @brief Public API of the automatic door state machine.
 *
 * @details The same API is implemented twice: with `switch-case`
 * (src/door_fsm.c) and with transition tables (src/door_fsm_table.c). Both
 * pass the same tests.
 *
 * The machine reaches the hardware only through the operations declared in
 * door_platform.h. The application keeps the context flags of
 * door_controller_t up to date and sends the events.
 *
 * @author Fabiano D'Acunti
 */

#ifndef DOOR_FSM_H
#define DOOR_FSM_H

#include <stdbool.h>

/** States of the door. */
typedef enum
{
    door_state_closed,   /**< Closed; initial state. */
    door_state_opening,  /**< Motor opening the door. */
    door_state_open,     /**< Open. */
    door_state_closing,  /**< Motor closing the door. */
    door_state_fault     /**< Motor disabled after a fault. */
} door_state_t;

/** Events of the door. */
typedef enum
{
    door_event_open_command,       /**< Request to open. */
    door_event_open_limit,         /**< Open limit switch reached. */
    door_event_close_command,      /**< Request to close. */
    door_event_closed_limit,       /**< Closed limit switch reached. */
    door_event_obstacle_detected,  /**< Obstacle detected in the passage. */
    door_event_motor_fault,        /**< Motor fault. */
    door_event_motion_timeout,     /**< The motion took too long. */
    door_event_reset               /**< Request to leave the fault state. */
} door_event_t;

/** Result of door_dispatch(). */
typedef enum
{
    door_result_transitioned,      /**< A transition was executed. */
    door_result_ignored,           /**< The event has no transition from the current state. */
    door_result_invalid_argument,  /**< The controller pointer is `NULL`. */
    door_result_invalid_state      /**< The stored state is not part of the model. */
} door_result_t;

/** Door controller: the current state and the context kept by the application. */
typedef struct
{
    door_state_t state;  /**< Current state. */
    bool passage_clear;  /**< Set by the application: the passage is clear (safety sensor level). */
    bool fault_cleared;  /**< Set by the application: the cause of the fault was removed. */
} door_controller_t;

/**
 * @brief Initializes the controller in door_state_closed.
 *
 * @details Precondition: the application has already confirmed that the door
 * is physically closed, for example by the closed limit switch. If the
 * position is unknown, handle that before normal operation starts.
 *
 * @param door Controller to initialize; `NULL` is ignored.
 */
void door_init(door_controller_t *door);

/**
 * @brief Processes one event to completion (run-to-completion).
 *
 * @details Each call executes at most one transition, in the order: exit of
 * the current state, transition action, new state, entry of the new state.
 * Do not call it from an interrupt service routine or from inside an action
 * of the same machine.
 *
 * @param door  Controller.
 * @param event Event to process.
 * @return door_result_transitioned, door_result_ignored,
 *         door_result_invalid_argument or door_result_invalid_state.
 */
door_result_t door_dispatch(door_controller_t *door, door_event_t event);

#endif /* DOOR_FSM_H */
