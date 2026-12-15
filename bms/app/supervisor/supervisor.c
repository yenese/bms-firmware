/** @file supervisor.c
 *
 * @brief Kritik görevler canlıysa IWDG'yi besler ve 1 Hz nabız LED'ini sürer; her turda durum LED'lerini günceller.
 */

#include <stdint.h>

#include "supervisor.h"
#include "bsp_gpio.h"
#include "bsp_iwdg.h"
#include "leds.h"

#define HEARTBEAT_LED_DIV 5U

static uint32_t hb_count = 0U;

bms_status_t supervisor_init(void)
{
    hb_count = 0U;

    return bsp_iwdg_start();
}

void supervisor_step(bool critical_alive, prot_faults_t faults, bms_time_ms_t now_ms)
{
    if (critical_alive)
    {
        (void)bsp_iwdg_feed();

        hb_count++;
        if (hb_count >= HEARTBEAT_LED_DIV)
        {
            hb_count = 0U;
            bsp_led_toggle(LED_HEARTBEAT);
        }
    }

    leds_step(faults, now_ms);
}
