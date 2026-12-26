/** @file fake_bsp_pwm.c
 *
 * @brief bsp_pwm.h sahtesi.
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "fake_bsp.h"

fake_pwm_t fake_pwm;

void fake_pwm_reset(void)
{
    memset(&fake_pwm, 0, sizeof(fake_pwm));
}

__attribute__((constructor)) static void fake_pwm_reset_register(void)
{
    bms_test_add_reset(fake_pwm_reset);
}

bms_status_t bsp_pwm_on(void)
{
    fake_pwm.on_count++;
    if (fake_pwm.on)
    {
        return BMS_OK;
    }
    if (fake_pwm.on_status == BMS_OK)
    {
        fake_pwm.on = true;
        fake_pwm.start_count++;
    }
    return fake_pwm.on_status;
}

bms_status_t bsp_pwm_off(void)
{
    fake_pwm.off_count++;
    if (!fake_pwm.on)
    {
        return BMS_OK;
    }
    if (fake_pwm.off_status == BMS_OK)
    {
        fake_pwm.on = false;
        fake_pwm.stop_count++;
    }
    return fake_pwm.off_status;
}

bool bsp_pwm_is_on(void)
{
    return fake_pwm.on;
}
