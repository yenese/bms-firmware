/** @file measurement.c
 *
 * @brief ADC ham verisini mA / mV'a, BQ76952 ölçümlerini mV / mA / 0,1 °C yapılmış çıktıya çevirir.
 *
 * ADC yolunda ara hesaplar 64 bit yapılır ve tek bölme en sonda yapılır (ara yuvarlama yok); sonuç tipine sığmazsa tur geçersiz sayılır. Geçersiz turda ölçüm
 * alanları 0'dır (son iyi değer tutulmaz); ADC okunabildiyse seq ve time_ms yine yazılır. BQ yolunda ilk
 * başarısız okumada tur bırakılır. BQ init başarısızsa sonraki turda yeniden denenir; iletişim hatası
 * yeniden init'e yol açmaz.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "measurement.h"
#include "board.h"
#include "bms_status.h"
#include "bms_types.h"
#include "bq76952.h"
#include "bsp_adc.h"

#define ADC_FULL_SCALE_COUNTS 4095U
#define PACK_MV_MAX           65535U

static const uint8_t cell_inputs[MEAS_CELL_COUNT] = BOARD_AFE_CELL_INPUTS;

static bq76952_dev_t dev;
static bool bq_ready;
static uint16_t adc_fail_count;
static uint16_t bq_fail_count;

static void count_fail(uint16_t *count)
{
    if (*count < UINT16_MAX)
    {
        (*count)++;
    }
}

static bool convert_adc(const adc_raw_t *raw, bms_ma_t *current_ma, bms_pack_mv_t *pack_mv)
{
    uint32_t vdda;
    uint64_t num;
    uint64_t off;
    uint64_t above;
    uint64_t ma;
    uint64_t pack;

    vdda = bsp_adc_vdda_mv(raw->vrefint);
    if (0U == vdda)
    {
        return false;
    }

    num = (uint64_t)raw->current * vdda;
    off = (uint64_t)ADC_CURRENT_OFFSET_MV * ADC_FULL_SCALE_COUNTS;
    above = (num > off) ? (num - off) : 0U;
    ma = (above * ADC_CURRENT_MA_PER_PIN_MV) / ADC_FULL_SCALE_COUNTS;
    if (ma > (uint64_t)INT32_MAX)
    {
        return false;
    }

    pack = ((uint64_t)raw->pack * vdda * ADC_PACK_SCALE_NUM) / ((uint64_t)ADC_FULL_SCALE_COUNTS * ADC_PACK_SCALE_DEN);
    if (pack > PACK_MV_MAX)
    {
        return false;
    }

    *current_ma = -(bms_ma_t)ma;
    *pack_mv = (bms_pack_mv_t)pack;
    return true;
}

static bms_status_t read_bq(meas_bq_t *a)
{
    bms_status_t st;

    st = bq76952_read_all_cells_mv(&dev, cell_inputs, a->cell_mv, MEAS_CELL_COUNT);
    if (BMS_OK != st)
    {
        return st;
    }

    st = bq76952_read_stack_mv(&dev, &a->stack_mv);
    if (BMS_OK != st)
    {
        return st;
    }

    st = bq76952_read_current_ma(&dev, &a->current_ma);
    if (BMS_OK != st)
    {
        return st;
    }

    st = bq76952_read_passed_charge(&dev, &a->passed_charge_mah, &a->passed_time_s);
    if (BMS_OK != st)
    {
        return st;
    }

    st = bq76952_read_temp(&dev, BQ76952_TEMP_INT, &a->temp_dc[0]);
    if (BMS_OK != st)
    {
        return st;
    }

    return bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &a->temp_dc[1]);
}

void measurement_init(void)
{
    (void)memset(&dev, 0, sizeof(dev));
    bq_ready = false;
    adc_fail_count = 0U;
    bq_fail_count = 0U;
}

void measurement_adc_step(meas_adc_t *out)
{
    adc_raw_t raw;
    bms_ma_t current_ma = 0;
    bms_pack_mv_t pack_mv = 0U;
    bool ok = false;

    if (NULL == out)
    {
        return;
    }

    (void)memset(out, 0, sizeof(*out));

    if (BMS_OK == bsp_adc_read_raw(&raw))
    {
        out->seq = raw.seq;
        out->time_ms = raw.time_ms;
        ok = convert_adc(&raw, &current_ma, &pack_mv);
    }

    if (ok)
    {
        out->current_ma = current_ma;
        out->pack_mv = pack_mv;
        out->valid = true;
        adc_fail_count = 0U;
    }
    else
    {
        count_fail(&adc_fail_count);
    }
    out->fail_count = adc_fail_count;
}

void measurement_bq_step(meas_bq_t *out)
{
    meas_bq_t tmp;
    bool ok = false;

    if (NULL == out)
    {
        return;
    }

    (void)memset(&tmp, 0, sizeof(tmp));

    if (!bq_ready)
    {
        bq_ready = (BMS_OK == bq76952_init(&dev));
    }

    if (bq_ready)
    {
        ok = (BMS_OK == read_bq(&tmp));
    }

    if (ok)
    {
        tmp.valid = true;
        bq_fail_count = 0U;
    }
    else
    {
        (void)memset(&tmp, 0, sizeof(tmp));
        count_fail(&bq_fail_count);
    }
    tmp.fail_count = bq_fail_count;

    *out = tmp;
}
