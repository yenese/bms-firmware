/** @file sw_timer.h
 *
 * @brief Yazılımsal ms kronometresi: başlat, durdur, geçen süre, süre aşımı.
 */

#ifndef SW_TIMER_H
#define SW_TIMER_H

#include <stdbool.h>
#include "bms_types.h"

typedef struct
{
    bool          active;
    bms_time_ms_t start_ms;
} sw_timer_t;

void          sw_timer_start(sw_timer_t *timer, bms_time_ms_t now_ms);
void          sw_timer_stop(sw_timer_t *timer);
bms_time_ms_t sw_timer_elapsed(const sw_timer_t *timer, bms_time_ms_t now_ms);
bool          sw_timer_expired(const sw_timer_t *timer, bms_time_ms_t now_ms, bms_time_ms_t period_ms);

#endif /* SW_TIMER_H */
