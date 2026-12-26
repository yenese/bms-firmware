/** @file measurement.c
 *
 * @brief ADC ham verisini mA / mV'a, BQ76952 ölçümlerini mV / mA / 0,1 °C yapılmış çıktıya çevirir.
 *
 * ADC yolunda ara hesaplar 64 bit yapılır ve tek bölme en sonda yapılır (ara yuvarlama yok); sonuç tipine ya da makullük
 * aralığına sığmazsa tur geçersiz sayılır. Geçersiz turda ölçüm alanları 0'dır (son iyi değer tutulmaz); ADC okunabildiyse
 * seq ve time_ms yine yazılır. BQ yolunda ilk başarısız okumada tur bırakılır; makullük/çapraz kontrolden geçemeyen veri
 * geçersiz sayılır. TS2 ve TS3 sırayla okunur (tur başına biri), I²C turu uzamasın diye. Ardışık iletişim hatasında
 * BQ yeniden init edilir, hazır değilken belirli aralıkla yeniden denenir; başarısız her denemeden sonra BQ PC12 darbesiyle yeniden başlatılır ve I²C birimi sıfırlanır.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "measurement.h"
#include "board.h"
#include "bms_limits.h"
#include "bms_status.h"
#include "bms_types.h"
#include "bq76952.h"
#include "bq76952_regs.h"
#include "bsp_adc.h"
#include "bsp_gpio.h"

#define ADC_FULL_SCALE_COUNTS     4095U
#define BQ_COMM_FAIL_REINIT_COUNT 16U
#define BQ_INIT_RETRY_CYCLES      8U

static const uint8_t cell_inputs[MEAS_CELL_COUNT] = BOARD_AFE_CELL_INPUTS;

static bq76952_dev_t dev;
static bool          bq_ready         = false;
static uint32_t      comm_fail_count  = 0U;
static uint32_t      init_wait_cycles = 0U;

static bms_deci_degc_t ntc_dc[MEAS_NTC_COUNT] = { MEAS_NTC_NONE, MEAS_NTC_NONE };
static uint32_t        next_ntc = MEAS_NTC_TS2;

static bms_ma_t avg_window[LIM_ADC_AVG_SAMPLES];
static int64_t  avg_sum = 0;
static uint32_t avg_count = 0U;
static uint32_t avg_next = 0U;
static uint32_t avg_seq = 0U;

static void reset_current_average(void)
{
    avg_sum = 0;
    avg_count = 0U;
    avg_next = 0U;
    avg_seq = 0U;
}

static bms_ma_t average_current(bms_ma_t current_ma, uint32_t seq)
{
    if ((avg_count == 0U) || (seq != avg_seq))
    {
        if (avg_count < LIM_ADC_AVG_SAMPLES)
        {
            avg_count++;
        }
        else
        {
            avg_sum -= avg_window[avg_next];
        }
        avg_window[avg_next] = current_ma;
        avg_sum += current_ma;
        avg_next = (avg_next + 1U) % LIM_ADC_AVG_SAMPLES;
        avg_seq = seq;
    }

    return (bms_ma_t)(avg_sum / (int64_t)avg_count);
}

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
    if (pack_n > LIM_MEAS_PACK_N_MAX_MV)
    {
        return false;
    }

    *current_ma = -(bms_ma_t)ma;
    *pack_n_mv = (bms_pack_mv_t)pack_n;

    return true;
}

static void reset_ntc(void)
{
    ntc_dc[MEAS_NTC_TS2] = MEAS_NTC_NONE;
    ntc_dc[MEAS_NTC_TS3] = MEAS_NTC_NONE;
    next_ntc = MEAS_NTC_TS2;
}

static bms_status_t read_next_ntc(meas_bq_t *bq_data)
{
    bq76952_temp_t sensor = (next_ntc == MEAS_NTC_TS2) ? BQ76952_TEMP_TS2 : BQ76952_TEMP_TS3;
    bms_deci_degc_t temp_dc;
    bms_status_t st;

    st = bq76952_read_temp(&dev, sensor, &temp_dc);
    if (st != BMS_OK)
    {
        return st;
    }

    if ((temp_dc < LIM_MEAS_TEMP_MIN_DC) || (temp_dc > LIM_MEAS_TEMP_MAX_DC))
    {
        temp_dc = MEAS_NTC_NONE;
    }
    ntc_dc[next_ntc] = temp_dc;
    next_ntc = (next_ntc == MEAS_NTC_TS2) ? MEAS_NTC_TS3 : MEAS_NTC_TS2;

    (void)memcpy(bq_data->ntc_dc, ntc_dc, sizeof(ntc_dc));
    return BMS_OK;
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

    st = bq76952_read_temp(&dev, BQ76952_TEMP_TS1, &bq_data->temp_dc[MEAS_TEMP_TS1]);
    if (st != BMS_OK)
    {
        return st;
    }

    return read_next_ntc(bq_data);
}

static bool ensure_bq_ready(void)
{
    if (bq_ready)
    {
        return true;
    }

    if (init_wait_cycles > 0U)
    {
        init_wait_cycles--;
        return false;
    }

    if (bq76952_init(&dev) == BMS_OK)
    {
        reset_ntc();
        bq_ready = true;
        comm_fail_count = 0U;
        init_wait_cycles = 0U;
        return true;
    }

    bq76952_recover(&dev);
    init_wait_cycles = BQ_INIT_RETRY_CYCLES - 1U;
    return false;
}

static void handle_comm_result(bms_status_t st)
{
    if (st == BMS_OK)
    {
        comm_fail_count = 0U;
        return;
    }

    comm_fail_count++;
    if (comm_fail_count >= BQ_COMM_FAIL_REINIT_COUNT)
    {
        bq_ready = false;
        comm_fail_count = 0U;
        init_wait_cycles = 0U;
    }
}

static bool bq_is_plausible(const meas_bq_t *bq_data)
{
    int32_t cell_sum_mv = 0;
    int32_t stack_diff_mv;
    uint32_t i;

    for (i = 0U; i < MEAS_CELL_COUNT; i++)
    {
        if ((bq_data->cell_mv[i] < LIM_MEAS_CELL_MIN_MV) ||
            (bq_data->cell_mv[i] > LIM_MEAS_CELL_MAX_MV))
        {
            return false;
        }
        cell_sum_mv += (int32_t)bq_data->cell_mv[i];
    }

    stack_diff_mv = cell_sum_mv - (int32_t)bq_data->stack_mv;
    if (stack_diff_mv < 0)
    {
        stack_diff_mv = -stack_diff_mv;
    }
    if (stack_diff_mv > LIM_MEAS_STACK_DIFF_MAX_MV)
    {
        return false;
    }

    for (i = 0U; i < MEAS_TEMP_COUNT; i++)
    {
        if ((bq_data->temp_dc[i] < LIM_MEAS_TEMP_MIN_DC) ||
            (bq_data->temp_dc[i] > LIM_MEAS_TEMP_MAX_DC))
        {
            return false;
        }
    }

    return true;
}

void measurement_init(void)
{
    (void)memset(&dev, 0, sizeof(dev));
    bq_ready = false;
    comm_fail_count = 0U;
    init_wait_cycles = 0U;
    reset_current_average();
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
        adc_data->current_avg_ma = average_current(current_ma, raw.seq);
        adc_data->pack_n_mv = pack_n_mv;
        adc_data->valid = true;
    }
    else
    {
        reset_current_average();
    }
}

void measurement_bq_step(meas_bq_t *bq_data)
{
    bms_status_t st;
    bool ok = false;

    if (bq_data == NULL)
    {
        return;
    }

    (void)memset(bq_data, 0, sizeof(*bq_data));

    if (ensure_bq_ready())
    {
        st = read_bq(bq_data);
        handle_comm_result(st);
        ok = (st == BMS_OK) && bq_is_plausible(bq_data);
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

static bool bq_has_active_alarm(const meas_bq_alarm_t *alarm_data)
{
    return ((alarm_data->safety_a | alarm_data->safety_b | alarm_data->safety_c |
             alarm_data->pf_a | alarm_data->pf_b | alarm_data->pf_c | alarm_data->pf_d) != 0U);
}

void measurement_bq_alarm_step(meas_bq_alarm_t *alarm_data)
{
    bq76952_safety_t safety;
    bq76952_pf_t pf;
    bool triggered;

    if (alarm_data == NULL)
    {
        return;
    }

    (void)memset(alarm_data, 0, sizeof(*alarm_data));
    if (!bq_ready)
    {
        return;
    }

    if (bq76952_read_alarm_status(&dev, &alarm_data->alarm_status) != BMS_OK)
    {
        return;
    }

    triggered = ((alarm_data->alarm_status & (BQ76952_ALARM_SSA | BQ76952_ALARM_SSBC | BQ76952_ALARM_PF)) != 0U) ||
                (bsp_pin_read(PIN_BQ_ALERT) == 0U);
    if (!triggered)
    {
        alarm_data->valid = true;
        return;
    }

    if ((bq76952_read_safety(&dev, &safety) != BMS_OK) || (bq76952_read_pf(&dev, &pf) != BMS_OK))
    {
        return;
    }

    alarm_data->safety_a = safety.status_a;
    alarm_data->safety_b = safety.status_b;
    alarm_data->safety_c = safety.status_c;
    alarm_data->pf_a = pf.status_a;
    alarm_data->pf_b = pf.status_b;
    alarm_data->pf_c = pf.status_c;
    alarm_data->pf_d = pf.status_d;

    if (!bq_has_active_alarm(alarm_data) && (alarm_data->alarm_status != 0U))
    {
        (void)bq76952_clear_alarm(&dev, alarm_data->alarm_status);
    }

    alarm_data->valid = true;
}
