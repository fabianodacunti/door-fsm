/**
 * @file door_platform.h
 * @brief Operations that the door state machine asks from the platform.
 *
 * @details The machine knows only these functions and never implements them.
 * On a microcontroller they drive the motor driver, a timer and the fault
 * indication; in the tests they only record the calls
 * (tests/fake_door_platform.c).
 *
 * @author Fabiano D'Acunti
 */

#ifndef DOOR_PLATFORM_H
#define DOOR_PLATFORM_H

/** Starts the motor in the opening direction. */
void platform_start_opening(void);

/** Starts the motor in the closing direction. */
void platform_start_closing(void);

/** Stops the motor. */
void platform_stop_motor(void);

/** Disables the motor driver, so that it ignores further commands. */
void platform_disable_motor(void);

/**
 * @brief Starts the motion timer.
 *
 * @details When it expires, the application must send
 * door_event_motion_timeout to the machine.
 */
void platform_start_motion_timer(void);

/** Cancels the motion timer. */
void platform_cancel_motion_timer(void);

/** Turns the fault indication on. */
void platform_indicate_fault(void);

/** Signals that an obstacle reversed the door. */
void platform_signal_obstacle(void);

/** Turns the fault indication off and enables the motor driver again. */
void platform_clear_fault(void);

#endif /* DOOR_PLATFORM_H */
