/** @file balancing.c
 *
 * @brief Share Bus dengeleme kuralı.
 *
 * balancing_set_enabled(false) ile (UART "bal 0") dengeleme zorla kapatılır.
 * BQ verisi geçersizse, arıza biti varsa, Katman 2 FAULT pini 1 ise ya da hücre NTC'si sınırdaysa balans saati
 * kapanır. Açma/kapatma kararı yalnız temiz ölçümle (saat kapalıyken ya da duraklamada) verilir: en yüksek hücre
 * alt sınırın altındaysa ya da ΔV kapatma eşiğindeyse kapanır, ΔV açma eşiğindeyse açılır, arada değişmez.
 * Açıkken saat periyodik olarak ölçüm için duraklatılır.
 */

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "balancing.h"
#include "bms_limits.h"
#include "bsp_gpio.h"
#include "bsp_pwm.h"
#include "sw_timer.h"

static volatile bool enabled   = true;
static volatile bool balancing = false;
static sw_timer_t    run_timer;
static sw_timer_t    pause_timer;

void balancing_set_enabled(bool enable)
{
    enabled = enable;
}

void balancing_step(const meas_bq_t *bq, prot_faults_t faults, bms_time_ms_t now_ms)
{
    bms_cell_mv_t min_mv;
    bms_cell_mv_t max_mv;
    bool clean;
    uint32_t i;

    if (bq == NULL)
    {
        return;
    }

    if (!enabled || !bq->valid || (faults != 0U) || (bsp_pin_read(PIN_L2_FAULT) == 1U) ||
        (bq->temp_dc[MEAS_TEMP_TS1] <= LIM_BAL_MIN_TEMP_DC) ||
        (bq->temp_dc[MEAS_TEMP_TS1] >= LIM_BAL_MAX_TEMP_DC))
    {
        balancing = false;
        sw_timer_stop(&run_timer);
        sw_timer_stop(&pause_timer);
        (void)bsp_pwm_off();
        return;
    }

    clean = !balancing ||
            (pause_timer.active && ((int32_t)(bq->time_ms - pause_timer.start_ms) >= (int32_t)LIM_BAL_SETTLE_MS));

    if (clean)
    {
        min_mv = bq->cell_mv[0];
        max_mv = bq->cell_mv[0];

        for (i = 1U; i < MEAS_CELL_COUNT; i++)
        {
            if (bq->cell_mv[i] < min_mv)
            {
                min_mv = bq->cell_mv[i];
            }
            if (bq->cell_mv[i] > max_mv)
            {
                max_mv = bq->cell_mv[i];
            }
        }

        if ((max_mv < LIM_BAL_MIN_CELL_MV) || ((max_mv - min_mv) <= LIM_BAL_STOP_DELTA_MV))
        {
            balancing = false;
        }
        else if ((max_mv - min_mv) >= LIM_BAL_START_DELTA_MV)
        {
            balancing = true;
        }
    }

    if (!balancing)
    {
        sw_timer_stop(&run_timer);
        sw_timer_stop(&pause_timer);
    }
    else if (!run_timer.active && !pause_timer.active)
    {
        sw_timer_start(&run_timer, now_ms);
    }
    else if (sw_timer_expired(&run_timer, now_ms, LIM_BAL_PERIOD_MS))
    {
        sw_timer_stop(&run_timer);
        sw_timer_start(&pause_timer, now_ms);
    }
    else if (sw_timer_expired(&pause_timer, now_ms, LIM_BAL_PAUSE_MS))
    {
        sw_timer_stop(&pause_timer);
        sw_timer_start(&run_timer, now_ms);
    }

    if (balancing && !pause_timer.active)
    {
        (void)bsp_pwm_on();
    }
    else
    {
        (void)bsp_pwm_off();
    }
}

bool balancing_is_active(void)
{
    return balancing;
}
