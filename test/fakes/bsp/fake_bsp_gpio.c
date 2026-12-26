/** @file fake_bsp_gpio.c
 *
 * @brief bsp_gpio.h sahtesi: LED, FET, ham pin, PC10 ve PC12.
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "fake_bsp.h"

fake_gpio_t fake_gpio;

void fake_gpio_reset(void)
{
    memset(&fake_gpio, 0, sizeof(fake_gpio));
    fake_gpio.pin[PIN_L2_FAULT] = 0U;
    fake_gpio.pin[PIN_BQ_ALERT] = 1U;
}

__attribute__((constructor)) static void fake_gpio_reset_register(void)
{
    bms_test_add_reset(fake_gpio_reset);
}

void fake_gpio_fire_fault(void)
{
    if (fake_gpio.fault_cb != NULL)
    {
        fake_gpio.fault_cb();
    }
}

void fake_gpio_fire_alert(void)
{
    if (fake_gpio.alert_cb != NULL)
    {
        fake_gpio.alert_cb();
    }
}

void bsp_led_on(led_t led)
{
    if (led < LED_COUNT)
    {
        fake_gpio.led[led] = true;
        fake_gpio.led_on_count[led]++;
    }
}

void bsp_led_off(led_t led)
{
    if (led < LED_COUNT)
    {
        fake_gpio.led[led] = false;
        fake_gpio.led_off_count[led]++;
    }
}

void bsp_led_toggle(led_t led)
{
    if (led < LED_COUNT)
    {
        fake_gpio.led[led] = !fake_gpio.led[led];
        fake_gpio.led_toggle_count[led]++;
    }
}

static void set_fet(fet_t fet, bool on)
{
    if (fet >= FET_COUNT)
    {
        return;
    }
    if (on)
    {
        fake_gpio.fet_on_count[fet]++;
    }
    else
    {
        fake_gpio.fet_off_count[fet]++;
    }
    if (fake_gpio.fet[fet] != on)
    {
        if (on)
        {
            fake_gpio.fet_rise_count[fet]++;
        }
        else
        {
            fake_gpio.fet_fall_count[fet]++;
        }
        if (fake_gpio.fet_log_count < FAKE_FET_LOG_SIZE)
        {
            fake_gpio.fet_log[fake_gpio.fet_log_count].fet = fet;
            fake_gpio.fet_log[fake_gpio.fet_log_count].on = on;
            fake_gpio.fet_log_count++;
        }
        fake_gpio.fet[fet] = on;
    }
}

void bsp_fet_on(fet_t fet)
{
    set_fet(fet, true);
}

void bsp_fet_off(fet_t fet)
{
    set_fet(fet, false);
}

bool bsp_fet_is_on(fet_t fet)
{
    return (fet < FET_COUNT) ? fake_gpio.fet[fet] : false;
}

uint8_t bsp_pin_read(pin_t pin)
{
    if (pin >= PIN_COUNT)
    {
        return 0U;
    }
    fake_gpio.pin_read_count[pin]++;
    return fake_gpio.pin[pin];
}

void bsp_latch_reset_on(void)
{
    fake_gpio.latch_reset_on_count++;
    fake_gpio.latch_reset = true;
}

void bsp_latch_reset_off(void)
{
    fake_gpio.latch_reset_off_count++;
    if (fake_gpio.latch_reset)
    {
        fake_gpio.latch_reset_pulse_count++;
    }
    fake_gpio.latch_reset = false;
}

void bsp_bq_reset_pulse(void)
{
    fake_gpio.bq_reset_count++;
    if (fake_gpio.delay_fn != NULL)
    {
        fake_gpio.delay_fn(BQ_RST_PULSE_MS);
    }
    fake_gpio.bq_reset_delay_ms += BQ_RST_PULSE_MS;
    if (fake_gpio.bq_reset_hook != NULL)
    {
        fake_gpio.bq_reset_hook();
    }
}

void bsp_gpio_set_fault_callback(void (*cb)(void))
{
    fake_gpio.fault_cb = cb;
}

void bsp_gpio_set_alert_callback(void (*cb)(void))
{
    fake_gpio.alert_cb = cb;
}

void bsp_gpio_set_delay_function(void (*delay_ms)(uint32_t ms))
{
    fake_gpio.delay_fn = delay_ms;
}
