/** @file fake_bsp_adc.c
 *
 * @brief bsp_adc.h sahtesi.
 */

#include <stddef.h>
#include <string.h>

#include "bms_test.h"
#include "board.h"
#include "fake_bsp.h"

fake_adc_t fake_adc;

void fake_adc_reset(void)
{
    memset(&fake_adc, 0, sizeof(fake_adc));
    fake_adc.vdda_mv = 3300U;
}

__attribute__((constructor)) static void fake_adc_reset_register(void)
{
    bms_test_add_reset(fake_adc_reset);
}

void fake_adc_set(uint16_t pack, uint16_t current, uint16_t vrefint, bms_time_ms_t time_ms)
{
    fake_adc.raw.pack = pack;
    fake_adc.raw.current = current;
    fake_adc.raw.vrefint = vrefint;
    fake_adc.raw.time_ms = time_ms;
    fake_adc.raw.seq++;
}

void fake_adc_sample(uint16_t pack, uint16_t current, uint16_t vrefint, bms_time_ms_t time_ms)
{
    fake_adc_set(pack, current, vrefint, time_ms);
    if (fake_adc.cb != NULL)
    {
        fake_adc.cb();
    }
}

bms_status_t bsp_adc_init(void)
{
    fake_adc.init_count++;
    if (fake_adc.init_count > 1U)
    {
        return BMS_ERR_STATE;
    }
    if (fake_adc.init_status == BMS_OK)
    {
        fake_adc.initialized = true;
    }
    return fake_adc.init_status;
}

bms_status_t bsp_adc_read_raw(adc_raw_t *raw)
{
    fake_adc.read_count++;
    if (raw == NULL)
    {
        return BMS_ERR_PARAM;
    }
    if (fake_adc.read_status != BMS_OK)
    {
        return fake_adc.read_status;
    }
    if (fake_adc.raw.seq == 0U)
    {
        return BMS_ERR_STATE;
    }
    *raw = fake_adc.raw;
    return BMS_OK;
}

void bsp_adc_set_callback(void (*cb)(void))
{
    fake_adc.cb = cb;
}

uint32_t bsp_adc_vdda_mv(uint16_t vrefint)
{
    return (vrefint == 0U) ? 0U : fake_adc.vdda_mv;
}
