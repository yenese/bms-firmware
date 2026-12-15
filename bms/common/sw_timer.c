/** @file sw_timer.c
 *
 * @brief Yazılımsal ms kronometresi: unsigned çıkarma ile taşmaya dayanıklı süre takibi.
 */

#include <stddef.h>
#include "sw_timer.h"

void sw_timer_start(sw_timer_t *timer, bms_time_ms_t now_ms)
{
    if (timer == NULL)
    {
        return;
    }

    timer->active = true;
    timer->start_ms = now_ms;
}

void sw_timer_stop(sw_timer_t *timer)
{
    if (timer == NULL)
    {
        return;
    }

    timer->active = false;
    timer->start_ms = 0U;
}

bms_time_ms_t sw_timer_elapsed(const sw_timer_t *timer, bms_time_ms_t now_ms)
{
    if ((timer == NULL) || !timer->active)
    {
        return 0U;
    }

    return now_ms - timer->start_ms;
}

bool sw_timer_expired(const sw_timer_t *timer, bms_time_ms_t now_ms, bms_time_ms_t period_ms)
{
    return (timer != NULL) && timer->active && ((now_ms - timer->start_ms) >= period_ms);
}
