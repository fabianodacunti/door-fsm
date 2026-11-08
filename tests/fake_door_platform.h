/**
 * @file fake_door_platform.h
 * @brief Test helpers of the fake platform: the log of requested operations.
 *
 * @author Fabiano D'Acunti
 */

#ifndef FAKE_DOOR_PLATFORM_H
#define FAKE_DOOR_PLATFORM_H

/** Clears the call log. */
void fake_reset(void);

/** @return Number of platform calls since the last fake_reset(). */
int  fake_call_count(void);

/**
 * @brief Compares the call log with the expected function names, in order.
 *
 * @return 1 when the log has exactly `count` calls, equal to `expected`; 0 otherwise.
 */
int  fake_calls_match(const char *const expected[], int count);

/** Checks the call log against a list of function names: CALLS_MATCH("a", "b"). */
#define CALLS_MATCH(...)                                               \
    fake_calls_match((const char *const[]){ __VA_ARGS__ },             \
                     (int)(sizeof((const char *const[]){ __VA_ARGS__ }) \
                           / sizeof(const char *)))

#endif /* FAKE_DOOR_PLATFORM_H */
