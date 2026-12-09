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

static bool convert_adc(const adc_raw_t *raw, bms_ma_t *current_ma, bms_pack_mv_t *pack_n_mv)
{
    uint32_t vdda;
    uint64_t num;
    uint64_t off;
    uint64_t above;
    uint64_t ma;
    uint64_t pack_n;

    vdda = bsp_adc_vdda_mv(raw->vrefint);
    if (vdda == 0U)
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

    pack_n = ((uint64_t)raw->pack * vdda * ADC_PACK_SCALE_NUM) / ((uint64_t)ADC_FULL_SCALE_COUNTS * ADC_PACK_SCALE_DEN);
    if (pack_n > PACK_MV_MAX)
    {
        return false;
    }

    *current_ma = -(bms_ma_t)ma;
    *pack_n_mv = (bms_pack_mv_t)pack_n;
    return true;
}

static bms_status_t read_bq(meas_bq_t *bq_data)
{
    bms_status_t st;

    st = bq76952_read_all_cells_mv(&dev, cell_inputs, bq_data->cell_mv, MEAS_CELL_COUNT);
    if (st != BMS_OK)
    {
        return st;
    }

    st = bq76952_read_stack_mv(&dev, &bq_data->stack_mv);
    if (st != BMS_OK)
    {
        return st;
    }

    st = bq76952_read_current_ma(&dev, &bq_data->current_ma);
    if (st != BMS_OK)
    {
        return st;
    }

    st = bq76952_read_passed_charge(&dev, &bq_data->passed_charge_mah, &bq_data->passed_time_s);
    if (st != BMS_OK)
    {
        return st;
    }

    st = bq76952_read_temp(&dev, BQ76952_TEMP_INT, &bq_data->temp_dc[MEAS_TEMP_INT]);
    if (st != BMS_OK)
    {
        return st;
    }

    return bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &bq_data->temp_dc[MEAS_TEMP_TS1]);
}

void measurement_init(void)
{
    (void)memset(&dev, 0, sizeof(dev));
    bq_ready = false;
}

void measurement_adc_step(meas_adc_t *adc_data)
{
    adc_raw_t raw;
    bms_ma_t current_ma = 0;
    bms_pack_mv_t pack_n_mv = 0U;
    bool ok = false;

    if (adc_data == NULL)
    {
        return;
    }

    (void)memset(adc_data, 0, sizeof(*adc_data));

    if (bsp_adc_read_raw(&raw) == BMS_OK)
    {
        adc_data->seq = raw.seq;
        adc_data->time_ms = raw.time_ms;
        ok = convert_adc(&raw, &current_ma, &pack_n_mv);
    }

    if (ok)
    {
        adc_data->current_ma = current_ma;
        adc_data->pack_n_mv = pack_n_mv;
        adc_data->valid = true;
    }
}

void measurement_bq_step(meas_bq_t *bq_data)
{
    bool ok = false;

    if (bq_data == NULL)
    {
        return;
    }

    (void)memset(bq_data, 0, sizeof(*bq_data));

    if (!bq_ready)
    {
        bq_ready = (bq76952_init(&dev) == BMS_OK);
    }

    if (bq_ready)
    {
        ok = (read_bq(bq_data) == BMS_OK);
    }

    if (ok)
    {
        bq_data->valid = true;
    }
    else
    {
        (void)memset(bq_data, 0, sizeof(*bq_data));
    }
}
