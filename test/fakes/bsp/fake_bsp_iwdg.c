/** @file fake_bsp_iwdg.c
 *
 * @brief bsp_iwdg.h sahtesi. bsp_iwdg_reset_mcu geri döner; dönmemesi gerekiyorsa kancada longjmp yapılır.
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "fake_bsp.h"

fake_iwdg_t fake_iwdg;

void fake_iwdg_reset(void)
{
    memset(&fake_iwdg, 0, sizeof(fake_iwdg));
}

__attribute__((constructor)) static void fake_iwdg_reset_register(void)
{
    bms_test_add_reset(fake_iwdg_reset);
}

bms_status_t bsp_iwdg_start(void)
{
    fake_iwdg.start_count++;
    if (fake_iwdg.started)
    {
        return BMS_ERR_STATE;
    }
    if (fake_iwdg.start_status == BMS_OK)
    {
        fake_iwdg.started = true;
    }
    return fake_iwdg.start_status;
}

bms_status_t bsp_iwdg_feed(void)
{
    if (!fake_iwdg.started)
    {
        return BMS_ERR_STATE;
    }
    if (fake_iwdg.feed_status == BMS_OK)
    {
        fake_iwdg.feed_count++;
    }
    return fake_iwdg.feed_status;
}

void bsp_iwdg_read_reset_cause(bool *by_watchdog, bool *by_power_loss)
{
    fake_iwdg.reset_cause_read_count++;
    if (by_watchdog != NULL)
    {
        *by_watchdog = fake_iwdg.reset_by_watchdog;
    }
    if (by_power_loss != NULL)
    {
        *by_power_loss = fake_iwdg.reset_by_power_loss;
    }
    fake_iwdg.reset_by_watchdog = false;
    fake_iwdg.reset_by_power_loss = false;
}

void bsp_iwdg_reset_mcu(void)
{
    fake_iwdg.reset_mcu_count++;
    if (fake_iwdg.reset_mcu_hook != NULL)
    {
        fake_iwdg.reset_mcu_hook();
    }
}
