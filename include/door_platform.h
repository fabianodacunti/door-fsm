/**
 * @file door_platform.h
 * @brief Operations that the door state machine asks from the platform.
 *
 * @details The machine knows only these functions and never implements them.
 * On a microcontroller they drive the motor driver; in the tests they only
 * record the calls (tests/fake_door_platform.c).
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

/** Signals that an obstacle reversed the door. */
void platform_signal_obstacle(void);

#endif /* DOOR_PLATFORM_H */
