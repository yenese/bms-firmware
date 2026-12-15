/** @file leds.c
 *
 * @brief Durum LED'leri: DSG, CHG ve dengeleme LED'leri durum varken sabit yanar.
 * Arıza LED'i (LED_FAULT, kırmızı) öncelik sırasıyla: PC6 = 1 ise 5 Hz, arıza biti varsa sabit, arıza
 * kaynaklı komut beklemesi varsa 1 Hz, yoksa sönük. Nabız LED'i (LED_HEARTBEAT) Supervisor görevinindir.
 */

#include <stdbool.h>
#include <stdint.h>

#include "leds.h"
#include "balancing.h"
#include "bsp_gpio.h"
#include "statemachine.h"

#define L2_BLINK_HALF_PERIOD_MS     100U
#define WAIT_BLINK_HALF_PERIOD_MS   500U

static void set_led(led_t led, bool on);

void leds_step(prot_faults_t faults, bms_time_ms_t now_ms)
{
    bool fault_on;

    if (bsp_pin_read(PIN_L2_FAULT) == 1U)
    {
        fault_on = ((now_ms / L2_BLINK_HALF_PERIOD_MS) % 2U) == 0U;
    }
    else if (faults != 0U)
    {
        fault_on = true;
    }
    else if (statemachine_fault_waiting())
    {
        fault_on = ((now_ms / WAIT_BLINK_HALF_PERIOD_MS) % 2U) == 0U;
    }
    else
    {
        fault_on = false;
    }

    set_led(LED_DSG, bsp_fet_is_on(FET_DSG));
    set_led(LED_CHG, bsp_fet_is_on(FET_CHG));
    set_led(LED_BAL, balancing_is_active());
    set_led(LED_FAULT, fault_on);
}

static void set_led(led_t led, bool on)
{
    if (on)
    {
        bsp_led_on(led);
    }
    else
    {
        bsp_led_off(led);
    }
}
