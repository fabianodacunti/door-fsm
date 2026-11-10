/**
 * @file fake_door_platform.c
 * @brief Test implementation of door_platform.h.
 *
 * @details Instead of driving hardware, each function records its name in a
 * log, so the tests check which operations were requested and in which order.
 *
 * @author Fabiano D'Acunti
 */
#include <string.h>

#include "door_platform.h"
#include "fake_door_platform.h"

#define FAKE_LOG_SIZE 16

static const char *call_log[FAKE_LOG_SIZE];
static int call_count;

static void record(const char *name)
{
    if (call_count < FAKE_LOG_SIZE)
    {
        call_log[call_count] = name;
    }
    call_count++;
}

void fake_reset(void)
{
    call_count = 0;
}

int fake_call_count(void)
{
    return call_count;
}

int fake_calls_match(const char *const expected[], int count)
{
    if (call_count != count)
    {
        return 0;
    }
    for (int i = 0; i < count; i++)
    {
        if (strcmp(call_log[i], expected[i]) != 0)
        {
            return 0;
        }
    }
    return 1;
}

void platform_start_opening(void)       { record("platform_start_opening"); }
void platform_start_closing(void)       { record("platform_start_closing"); }
void platform_stop_motor(void)          { record("platform_stop_motor"); }
void platform_disable_motor(void)       { record("platform_disable_motor"); }
void platform_start_motion_timer(void)  { record("platform_start_motion_timer"); }
void platform_cancel_motion_timer(void) { record("platform_cancel_motion_timer"); }
void platform_indicate_fault(void)      { record("platform_indicate_fault"); }
void platform_signal_obstacle(void)     { record("platform_signal_obstacle"); }
void platform_clear_fault(void)         { record("platform_clear_fault"); }
